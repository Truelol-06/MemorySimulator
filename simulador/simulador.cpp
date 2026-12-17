// ============================================================================
//  SIMULADOR DE TECNICAS DE COLOCACION DE MEMORIA Y PLANIFICACION DE PROCESOS
//  Equipo 2: Mejor Ajuste + Buddy System (se elige UNO al iniciar) + Round Robin
//
//  Interfaz de texto. Controles durante la simulacion:
//     P = pausa / continuar      N = avanzar un ciclo (en pausa)
//     + = mas rapido             - = mas lento
//     M = mapa detallado de la memoria      Q = terminar y ver estadisticas
//
//  Formato de salida (como el ejemplo del requerimiento):
//     proceso [Id,tamano,cuanto]     hueco [0,tamano,0]
//     En Buddy System un bloque se muestra [Id,(solicitado-bloque),cuanto]
//
//  Uso:  simulador.exe [semilla]
//  Si se compila con /DSIM_VERIFICAR (o -DSIM_VERIFICAR) se activa una
//  auto-verificacion de la memoria en cada ciclo y no hay esperas reales.
// ============================================================================

#include <iostream>
#include <iomanip>
#include <vector>
#include <queue>
#include <string>
#include <cstdlib>
#include <cctype>
#include <ctime>
#include <thread>
#include <chrono>
#include <algorithm>
#include <conio.h>

using namespace std;

// ---------------------------------------------------------------------------
// Constantes del requerimiento y opciones de presentacion
// ---------------------------------------------------------------------------

const int MIN_SPLIT_KB = 32;          // Tamano minimo de split (y bloque minimo de Buddy)
const int VELOCIDAD_MAX_MS = 5000;    // Velocidad mas lenta permitida (ms por ciclo)
const int PASO_VELOCIDAD_MS = 250;    // Cuanto cambia la velocidad con + y -

// Buddy System: false = ' # ' entre TODOS los bloques;
//               true  = ' # ' solo entre dos bloques que son buddies (izquierdo # derecho).
const bool SEPARAR_SOLO_PAREJAS_BUDDY = false;

// ---------------------------------------------------------------------------
// Reloj (en modo verificacion es un reloj falso, para no esperar de verdad)
// ---------------------------------------------------------------------------

#ifdef SIM_VERIFICAR
static long long relojFalsoMs = 0;
static long long ahoraMs() { return relojFalsoMs; }
static void dormir(int ms) { relojFalsoMs += ms; }
#else
static long long ahoraMs() {
    return chrono::duration_cast<chrono::milliseconds>(
        chrono::steady_clock::now().time_since_epoch()).count();
}
static void dormir(int ms) {
    this_thread::sleep_for(chrono::milliseconds(ms));
}
#endif

// ---------------------------------------------------------------------------
// Estructuras
// ---------------------------------------------------------------------------

// Proceso generado, todavia sin memoria.
struct Proceso {
    int id;
    int tamSolicitado;
    int cuantoRestante;   // Tiempo total que necesita
    int cicloLlegada;     // Ciclo en que fue generado
};

// Bloque contiguo de memoria (ocupado o libre).
struct BloqueMemoria {
    int idProceso;        // 0 = bloque libre
    int tamSolicitado;    // Memoria que pidio el proceso (0 si esta libre)
    int tamBloque;        // Memoria realmente asignada
    int cuanto;           // Tiempo restante del proceso
    int direccionInicio;  // Direccion inicial del bloque
    int cicloLlegada;     // Ciclo en que llego el proceso (para estadisticas)
};

enum ModoAlgoritmo {
    MEJOR_AJUSTE = 1,
    BUDDY_SYSTEM = 2
};

static BloqueMemoria crearHueco(int tam, int direccion) {
    return BloqueMemoria{ 0, 0, tam, 0, direccion, 0 };
}

// ---------------------------------------------------------------------------
// Simulador
// ---------------------------------------------------------------------------

class SimuladorSO {

private:

    // Parametros configurables
    int memoriaTotalKB;
    int quantumSistema;
    int tamMaxProceso;
    int cuantoMaxProceso;
    int velocidadMs;
    ModoAlgoritmo modo;
    unsigned semilla;

    // Estado
    vector<BloqueMemoria> memoria;   // Lista de bloques ordenada por direccion
    queue<int> colaRR;               // Ids de los procesos listos (Round Robin)
    Proceso procesoPendiente;        // Proceso listo para entrar a memoria
    bool hayPendiente = false;
    int contadorIds = 1;
    int ciclos = 0;

    // Control
    bool pausado = false;
    bool pasoManual = false;
    bool terminar = false;
    bool memoriaYaImpresa = false;   // La ultima linea impresa ya fue la memoria final

    // Estadisticas
    int procesosGenerados = 0;
    int procesosIngresados = 0;
    int procesosTerminados = 0;
    int ciclosEnEspera = 0;
    long long sumaTurnaround = 0;
    long long sumaEspera = 0;
    double sumaOcupacion = 0;
    double picoOcupacion = 0;
    double sumaFragInterna = 0;
    double sumaFragExterna = 0;

    // ------------------------------------------------------------------
    // Utilidades
    // ------------------------------------------------------------------

    // Menor potencia de 2 (minimo 32 KB) que alcanza para 'tam'.
    int siguientePotencia2(int tam) const {
        int p = MIN_SPLIT_KB;
        while (p < tam) {
            p *= 2;
        }
        return p;
    }

    // Genera un proceso aleatorio si no hay uno esperando: siempre hay uno listo para entrar.
    void asegurarProcesoListo() {
        if (!hayPendiente) {
            procesoPendiente.id = contadorIds++;
            procesoPendiente.tamSolicitado = 16 + (rand() % (tamMaxProceso - 15));
            procesoPendiente.cuantoRestante = 1 + (rand() % cuantoMaxProceso);
            procesoPendiente.cicloLlegada = ciclos;
            hayPendiente = true;
            procesosGenerados++;
        }
    }

    // Los bloques i e i+1 son buddies: mismo tamano, el izquierdo esta alineado
    // a 2*tamano y el derecho empieza justo donde termina el izquierdo.
    bool sonBuddies(size_t i) const {
        if (i + 1 >= memoria.size()) {
            return false;
        }
        int tam = memoria[i].tamBloque;
        return memoria[i + 1].tamBloque == tam &&
               memoria[i].direccionInicio % (2 * tam) == 0 &&
               memoria[i + 1].direccionInicio == memoria[i].direccionInicio + tam;
    }

    bool sonBuddiesLibres(size_t i) const {
        return sonBuddies(i) && memoria[i].idProceso == 0 && memoria[i + 1].idProceso == 0;
    }

    // ------------------------------------------------------------------
    // ALGORITMO 1: MEJOR AJUSTE
    // Elige el hueco libre MAS PEQUENO donde cabe el proceso (empate: el de menor direccion).
    // Si el sobrante es >= 32 KB, el hueco se divide; si no, el proceso se queda con todo
    // el hueco (fragmentacion interna).
    // ------------------------------------------------------------------

    bool asignarMejorAjuste(const Proceso& p) {

        int mejorIdx = -1;

        for (size_t i = 0; i < memoria.size(); i++) {
            if (memoria[i].idProceso == 0 && memoria[i].tamBloque >= p.tamSolicitado) {
                if (mejorIdx == -1 || memoria[i].tamBloque < memoria[mejorIdx].tamBloque) {
                    mejorIdx = static_cast<int>(i);
                }
            }
        }

        if (mejorIdx == -1) {
            return false;   // No hay hueco suficiente
        }

        int dirBase = memoria[mejorIdx].direccionInicio;
        int tamHueco = memoria[mejorIdx].tamBloque;
        int sobrante = tamHueco - p.tamSolicitado;
        int tamAsignado = (sobrante >= MIN_SPLIT_KB) ? p.tamSolicitado : tamHueco;

        memoria[mejorIdx] = BloqueMemoria{
            p.id, p.tamSolicitado, tamAsignado, p.cuantoRestante, dirBase, p.cicloLlegada };

        if (tamAsignado < tamHueco) {
            memoria.insert(memoria.begin() + mejorIdx + 1,
                           crearHueco(tamHueco - tamAsignado, dirBase + tamAsignado));
        }
        return true;
    }

    // ------------------------------------------------------------------
    // ALGORITMO 2: BUDDY SYSTEM
    // El bloque es potencia de 2 (minimo 32 KB). Se toma el bloque libre mas pequeno
    // que alcance y se parte por la mitad hasta llegar al tamano necesario.
    // ------------------------------------------------------------------

    bool asignarBuddy(const Proceso& p) {

        int tamRequerido = siguientePotencia2(p.tamSolicitado);

        int idx = -1;

        for (size_t i = 0; i < memoria.size(); i++) {
            if (memoria[i].idProceso == 0 && memoria[i].tamBloque >= tamRequerido) {
                if (idx == -1 || memoria[i].tamBloque < memoria[idx].tamBloque) {
                    idx = static_cast<int>(i);
                }
            }
        }

        if (idx == -1) {
            return false;
        }

        // Partir el bloque: la mitad izquierda se conserva y la derecha (su buddy) queda libre.
        while (memoria[idx].tamBloque > tamRequerido) {
            int mitad = memoria[idx].tamBloque / 2;
            int dirMitad = memoria[idx].direccionInicio + mitad;
            memoria[idx].tamBloque = mitad;
            memoria.insert(memoria.begin() + idx + 1, crearHueco(mitad, dirMitad));
        }

        memoria[idx].idProceso = p.id;
        memoria[idx].tamSolicitado = p.tamSolicitado;
        memoria[idx].cuanto = p.cuantoRestante;
        memoria[idx].cicloLlegada = p.cicloLlegada;
        return true;
    }

    // ------------------------------------------------------------------
    // Liberar memoria y fusionar huecos
    // ------------------------------------------------------------------

    // Convierte el bloque del proceso en hueco (todavia sin fusionar).
    void liberarProceso(int idProc) {
        for (auto& b : memoria) {
            if (b.idProceso == idProc) {
                b.idProceso = 0;
                b.tamSolicitado = 0;
                b.cuanto = 0;
                b.cicloLlegada = 0;
            }
        }
    }

    // Fusiona huecos. Devuelve cuantas fusiones hizo.
    //   Mejor Ajuste: une cualquier par de huecos contiguos.
    //   Buddy System: une solo buddies libres, y repite hacia arriba.
    int condensar() {

        int fusiones = 0;

        if (modo == MEJOR_AJUSTE) {

            for (size_t i = 0; i + 1 < memoria.size();) {
                if (memoria[i].idProceso == 0 && memoria[i + 1].idProceso == 0) {
                    memoria[i].tamBloque += memoria[i + 1].tamBloque;
                    memoria.erase(memoria.begin() + i + 1);
                    fusiones++;
                }
                else {
                    i++;
                }
            }
        }
        else {

            bool fusionado = true;

            while (fusionado) {
                fusionado = false;
                for (size_t i = 0; i + 1 < memoria.size(); i++) {
                    if (sonBuddiesLibres(i)) {
                        memoria[i].tamBloque *= 2;
                        memoria.erase(memoria.begin() + i + 1);
                        fusiones++;
                        fusionado = true;
                        break;
                    }
                }
            }
        }

        return fusiones;
    }

    // ------------------------------------------------------------------
    // Impresion
    // ------------------------------------------------------------------

    static void imprimirProceso(int id, int tam, int cuanto) {
        cout << "[" << id << "," << tam << "," << cuanto << "]";
    }

    void imprimirBloque(const BloqueMemoria& b) const {

        if (b.idProceso == 0) {
            cout << "[0," << b.tamBloque << ",0]";
        }
        else if (modo == BUDDY_SYSTEM || b.tamBloque != b.tamSolicitado) {
            // [id,(solicitado-bloque),cuanto]: se ve el tamano pedido y el asignado
            cout << "[" << b.idProceso << ",(" << b.tamSolicitado << "-" << b.tamBloque
                 << ")," << b.cuanto << "]";
        }
        else {
            imprimirProceso(b.idProceso, b.tamBloque, b.cuanto);
        }
    }

    // Estado de la memoria. En Buddy los bloques se separan con ' # '.
    void imprimirMemoria() {

        cout << "Memoria: ";

        for (size_t i = 0; i < memoria.size(); i++) {
            if (i > 0) {
                bool poner = (modo == BUDDY_SYSTEM) &&
                             (!SEPARAR_SOLO_PAREJAS_BUDDY || sonBuddies(i - 1));
                cout << (poner ? " # " : " ");
            }
            imprimirBloque(memoria[i]);
        }

        cout << endl;
        memoriaYaImpresa = true;
    }

    // Mapa detallado (tecla M): direcciones, tamanos y desperdicio de cada bloque.
    void imprimirMapaDetallado() const {

        cout << "\n--- MAPA DE MEMORIA (" << memoriaTotalKB << " KB) ---" << endl;
        cout << left << setw(9) << "Inicio" << setw(9) << "Fin" << setw(9) << "Bloque"
             << setw(10) << "Estado" << setw(9) << "Proceso" << setw(12) << "Solicitado"
             << "Desperdicio" << endl;

        for (const auto& b : memoria) {
            cout << left << setw(9) << b.direccionInicio
                 << setw(9) << (b.direccionInicio + b.tamBloque - 1)
                 << setw(9) << b.tamBloque
                 << setw(10) << (b.idProceso == 0 ? "Libre" : "Ocupado");
            if (b.idProceso == 0) {
                cout << setw(9) << "-" << setw(12) << "-" << "-" << endl;
            }
            else {
                cout << setw(9) << b.idProceso << setw(12) << b.tamSolicitado
                     << (b.tamBloque - b.tamSolicitado) << endl;
            }
        }
        cout << endl;
    }

    // Cola de Round Robin, en orden de atencion.
    void imprimirColaRR() const {

        cout << "Lista RR: ";

        if (colaRR.empty()) {
            cout << "(vacia)" << endl;
            return;
        }

        queue<int> copia = colaRR;
        bool primero = true;

        while (!copia.empty()) {
            int id = copia.front();
            copia.pop();
            for (const auto& b : memoria) {
                if (b.idProceso == id) {
                    if (!primero) {
                        cout << " ";
                    }
                    imprimirProceso(b.idProceso, b.tamSolicitado, b.cuanto);
                    primero = false;
                    break;
                }
            }
        }
        cout << endl;
    }

    // ------------------------------------------------------------------
    // Round Robin
    // ------------------------------------------------------------------

    void ejecutarRoundRobin() {

        if (colaRR.empty()) {
            cout << "No hay procesos para ejecutar." << endl;
            return;
        }

        // 1. El primero de la cola recibe el procesador.
        int idActual = colaRR.front();
        colaRR.pop();

        for (size_t i = 0; i < memoria.size(); i++) {

            if (memoria[i].idProceso != idActual) {
                continue;
            }

            int tamProceso = memoria[i].tamSolicitado;
            int tiempoEjecutado = min(quantumSistema, memoria[i].cuanto);

            cout << "Atendiendo proceso ";
            imprimirProceso(idActual, tamProceso, memoria[i].cuanto);
            cout << " (usa " << tiempoEjecutado << ")" << endl;

            // 2. Descontar el tiempo ejecutado.
            memoria[i].cuanto -= tiempoEjecutado;
            int cicloLlegada = memoria[i].cicloLlegada;
            bool termino = (memoria[i].cuanto == 0);

            // 3. Si no termino, regresa al final de la cola.
            if (!termino) {
                colaRR.push(idActual);
            }

            imprimirColaRR();

            // 4. Si termino: descargar, liberar memoria y fusionar huecos.
            if (termino) {

                cout << "Descargando proceso ";
                imprimirProceso(idActual, tamProceso, 0);
                cout << endl;

                liberarProceso(idActual);
                procesosTerminados++;
                sumaTurnaround += ciclos - cicloLlegada;

                imprimirMemoria();   // Hueco recien liberado, todavia sin fusionar

                if (condensar() > 0) {
                    cout << "Condensando huecos" << endl;
                    imprimirMemoria();
                }
            }
            return;
        }

        cout << "Advertencia: proceso no encontrado en memoria." << endl;
    }

    // ------------------------------------------------------------------
    // Estadisticas
    // ------------------------------------------------------------------

    void muestrearEstadisticas() {

        int usado = 0;
        int desperdicio = 0;
        int libreTotal = 0;
        int huecoMayor = 0;

        for (const auto& b : memoria) {
            if (b.idProceso == 0) {
                libreTotal += b.tamBloque;
                huecoMayor = max(huecoMayor, b.tamBloque);
            }
            else {
                usado += b.tamBloque;
                desperdicio += b.tamBloque - b.tamSolicitado;
            }
        }

        double ocupacion = 100.0 * usado / memoriaTotalKB;
        sumaOcupacion += ocupacion;
        picoOcupacion = max(picoOcupacion, ocupacion);
        sumaFragInterna += desperdicio;
        sumaFragExterna += libreTotal - huecoMayor;
    }

    void imprimirEstadisticas() const {

        cout << "\n--- ESTADISTICAS FINALES ---" << endl;
        cout << fixed << setprecision(2);

        cout << "Algoritmo de memoria: "
             << (modo == MEJOR_AJUSTE ? "Mejor Ajuste" : "Buddy System") << endl;
        cout << "Ciclos ejecutados: " << ciclos << endl;
        cout << "Procesos generados: " << procesosGenerados << endl;
        cout << "Procesos que entraron a memoria: " << procesosIngresados << endl;
        cout << "Procesos atendidos (terminados): " << procesosTerminados << endl;
        cout << "Ciclos con el proceso listo esperando memoria: " << ciclosEnEspera << endl;

        if (procesosTerminados > 0) {
            cout << "Tiempo medio de atencion (llegada a termino): "
                 << static_cast<double>(sumaTurnaround) / procesosTerminados << " ciclos" << endl;
        }
        if (procesosIngresados > 0) {
            cout << "Espera media por memoria: "
                 << static_cast<double>(sumaEspera) / procesosIngresados << " ciclos" << endl;
        }
        if (ciclos > 0) {
            cout << "Ocupacion media de memoria: " << sumaOcupacion / ciclos
                 << " % (maxima " << picoOcupacion << " %)" << endl;
            cout << "Fragmentacion interna media: " << sumaFragInterna / ciclos << " KB" << endl;
            cout << "Fragmentacion externa media: " << sumaFragExterna / ciclos << " KB" << endl;
        }

        cout << "Procesos en memoria al terminar: " << colaRR.size() << endl;
        if (hayPendiente) {
            cout << "Proceso pendiente de ingreso: ";
            imprimirProceso(procesoPendiente.id, procesoPendiente.tamSolicitado,
                            procesoPendiente.cuantoRestante);
            cout << endl;
        }
        cout << "\nSimulacion finalizada." << endl;
    }

    // ------------------------------------------------------------------
    // Auto-verificacion (solo con SIM_VERIFICAR): devuelve "" si todo esta bien.
    // ------------------------------------------------------------------

#ifdef SIM_VERIFICAR
    string verificarIntegridad() const {

        if (memoria.empty() || memoria[0].direccionInicio != 0) {
            return "la memoria no empieza en 0";
        }

        int esperado = 0;
        vector<int> idsEnMemoria;

        for (size_t i = 0; i < memoria.size(); i++) {
            const BloqueMemoria& b = memoria[i];

            if (b.tamBloque <= 0 || b.direccionInicio != esperado) {
                return "bloques traslapados, con huecos o vacios";
            }
            esperado += b.tamBloque;

            if (b.idProceso == 0) {
                if (i + 1 < memoria.size() && memoria[i + 1].idProceso == 0 &&
                    modo == MEJOR_AJUSTE) {
                    return "dos huecos contiguos sin fusionar (Mejor Ajuste)";
                }
                if (modo == BUDDY_SYSTEM && sonBuddiesLibres(i)) {
                    return "dos buddies libres sin fusionar";
                }
            }
            else {
                idsEnMemoria.push_back(b.idProceso);
                if (b.tamSolicitado <= 0 || b.tamBloque < b.tamSolicitado || b.cuanto <= 0) {
                    return "bloque ocupado con datos invalidos";
                }
                if (modo == MEJOR_AJUSTE && b.tamBloque - b.tamSolicitado >= MIN_SPLIT_KB) {
                    return "Mejor Ajuste desperdicio un sobrante que debio dividirse";
                }
                if (modo == BUDDY_SYSTEM && b.tamBloque != siguientePotencia2(b.tamSolicitado)) {
                    return "bloque Buddy con tamano incorrecto";
                }
            }

            if (modo == BUDDY_SYSTEM) {
                int t = b.tamBloque;
                if (t < MIN_SPLIT_KB || (t & (t - 1)) != 0 || b.direccionInicio % t != 0) {
                    return "bloque Buddy no es potencia de 2 o no esta alineado";
                }
            }
        }

        if (esperado != memoriaTotalKB) {
            return "la suma de los bloques no es la memoria total";
        }

        // Cada proceso en memoria aparece una sola vez y esta en la cola de Round Robin.
        vector<int> idsCola;
        queue<int> copia = colaRR;
        while (!copia.empty()) {
            idsCola.push_back(copia.front());
            copia.pop();
        }
        sort(idsEnMemoria.begin(), idsEnMemoria.end());
        sort(idsCola.begin(), idsCola.end());
        if (adjacent_find(idsEnMemoria.begin(), idsEnMemoria.end()) != idsEnMemoria.end()) {
            return "un proceso ocupa dos bloques";
        }
        if (idsEnMemoria != idsCola) {
            return "los procesos en memoria no coinciden con la cola de Round Robin";
        }
        if (hayPendiente && binary_search(idsEnMemoria.begin(), idsEnMemoria.end(),
                                          procesoPendiente.id)) {
            return "el proceso pendiente ya tiene memoria";
        }
        return "";
    }
#endif

    // ------------------------------------------------------------------
    // Teclado y ciclo
    // ------------------------------------------------------------------

    void procesarTeclas() {

        while (_kbhit()) {

            int tecla = _getch();

            if (tecla == 0 || tecla == 224) {   // Teclas especiales (flechas...): se ignoran
                _getch();
                continue;
            }

            switch (tolower(tecla)) {

            case 'q':
                terminar = true;
                break;

            case 'p':
                pausado = !pausado;
                if (pausado) {
                    cout << "\n[PAUSA] P continuar | N un ciclo | M mapa de memoria | Q terminar"
                         << endl;
                }
                else {
                    cout << "\n[CONTINUA]" << endl;
                }
                break;

            case 'n':
                if (pausado) {
                    pasoManual = true;
                }
                break;

            case '+':
            case '=':
                velocidadMs = max(0, velocidadMs - PASO_VELOCIDAD_MS);
                cout << "[Velocidad: " << velocidadMs << " ms por ciclo]" << endl;
                break;

            case '-':
                velocidadMs = min(VELOCIDAD_MAX_MS, velocidadMs + PASO_VELOCIDAD_MS);
                cout << "[Velocidad: " << velocidadMs << " ms por ciclo]" << endl;
                break;

            case 'm':
                imprimirMapaDetallado();
                break;

            default:
                break;
            }
        }
    }

    void ejecutarCiclo() {

        ciclos++;
        memoriaYaImpresa = false;

        cout << "\n--- CICLO " << ciclos << " ---" << endl;

        // 1. Intentar que entre el proceso listo para entrar (uno por ciclo).
        asegurarProcesoListo();

        bool entro = (modo == MEJOR_AJUSTE) ? asignarMejorAjuste(procesoPendiente)
                                            : asignarBuddy(procesoPendiente);

        if (entro) {
            cout << "Entra Proceso ";
            imprimirProceso(procesoPendiente.id, procesoPendiente.tamSolicitado,
                            procesoPendiente.cuantoRestante);
            cout << endl;

            colaRR.push(procesoPendiente.id);
            procesosIngresados++;
            sumaEspera += ciclos - procesoPendiente.cicloLlegada;
            hayPendiente = false;
        }
        else {
            cout << "En espera ";
            imprimirProceso(procesoPendiente.id, procesoPendiente.tamSolicitado,
                            procesoPendiente.cuantoRestante);
            cout << " (sin espacio)" << endl;
            ciclosEnEspera++;
        }

        // 2. Turno de Round Robin (si termina, descarga y fusiona huecos).
        ejecutarRoundRobin();

        // 3. Estado al final del ciclo.
        if (!memoriaYaImpresa) {
            imprimirMemoria();
        }

        // 4. Siempre debe haber un proceso listo para entrar.
        asegurarProcesoListo();
        cout << "Siguiente en entrar: ";
        imprimirProceso(procesoPendiente.id, procesoPendiente.tamSolicitado,
                        procesoPendiente.cuantoRestante);
        cout << endl;

        muestrearEstadisticas();

#ifdef SIM_VERIFICAR
        string error = verificarIntegridad();
        if (!error.empty()) {
            cout << "ERROR INTERNO en el ciclo " << ciclos << ": " << error << endl;
            exit(3);
        }
#endif
    }

    // Espera entre ciclos atendiendo el teclado (los controles responden al instante).
    void esperarSiguienteCiclo() {

        long long inicio = ahoraMs();

        while (!terminar && !pausado && ahoraMs() - inicio < velocidadMs) {
            procesarTeclas();
            dormir(20);
        }
    }

public:

    SimuladorSO(int memMB, int qSis, int maxMemProc, int maxCuanto, int velMs,
                ModoAlgoritmo m, unsigned semillaInicial) {

        memoriaTotalKB = memMB * 1024;
        quantumSistema = qSis;
        tamMaxProceso = maxMemProc;
        cuantoMaxProceso = maxCuanto;
        velocidadMs = velMs;
        modo = m;
        semilla = semillaInicial;

        srand(semilla);

        // Memoria inicial: un solo hueco con toda la memoria.
        memoria.push_back(crearHueco(memoriaTotalKB, 0));

        // Desde el inicio hay un proceso listo para entrar.
        asegurarProcesoListo();
    }

    void ejecutar() {

        cout << "\n=== SIMULADOR DE SISTEMAS OPERATIVOS ===" << endl;
        cout << "Algoritmo: " << (modo == MEJOR_AJUSTE ? "Mejor Ajuste" : "Buddy System")
             << " | Memoria: " << memoriaTotalKB << " KB"
             << " | Cuanto del sistema: " << quantumSistema << endl;
        cout << "Tamano maximo de proceso: " << tamMaxProceso << " KB"
             << " | Cuanto maximo por proceso: " << cuantoMaxProceso
             << " | Velocidad: " << velocidadMs << " ms/ciclo"
             << " | Semilla: " << semilla << endl;
        cout << "Teclas: P pausa/continuar | N un ciclo (en pausa) | + / - velocidad"
             << " | M mapa de memoria | Q terminar" << endl;

        cout << "\nInicio: ";
        imprimirMemoria();
        cout << "Siguiente en entrar: ";
        imprimirProceso(procesoPendiente.id, procesoPendiente.tamSolicitado,
                        procesoPendiente.cuantoRestante);
        cout << endl;

        while (!terminar) {

            procesarTeclas();

            if (terminar) {
                break;
            }

            // En pausa no se avanza, salvo que el usuario pida un ciclo con N.
            if (pausado && !pasoManual) {
                dormir(20);
                continue;
            }

            pasoManual = false;
            ejecutarCiclo();
            esperarSiguienteCiclo();
        }

        imprimirEstadisticas();
    }
};

// ---------------------------------------------------------------------------
// Configuracion (con validacion: si el dato no es valido se vuelve a pedir)
// ---------------------------------------------------------------------------

static int leerEntero(const string& pregunta, int minimo, int maximo) {

    while (true) {

        cout << pregunta;

        int valor = 0;

        if (cin >> valor && valor >= minimo && valor <= maximo) {
            return valor;
        }

        if (cin.eof()) {
            cout << "\nEntrada terminada." << endl;
            exit(1);
        }

        cin.clear();
        cin.ignore(10000, '\n');
        cout << "  Valor no valido: debe ser un numero entre " << minimo << " y " << maximo
             << "." << endl;
    }
}

static int leerMemoriaMB() {

    while (true) {
        int mb = leerEntero("Tamano de memoria en MB (1, 4 u 8): ", 1, 8);
        if (mb == 1 || mb == 4 || mb == 8) {
            return mb;
        }
        cout << "  La memoria solo puede ser de 1, 4 u 8 MB." << endl;
    }
}

int main(int argc, char** argv) {

    unsigned semilla = static_cast<unsigned>(time(nullptr));

    if (argc > 1) {
        semilla = static_cast<unsigned>(strtoul(argv[1], nullptr, 10));
    }

    cout << "========================================" << endl;
    cout << " CONFIGURACION DEL SIMULADOR" << endl;
    cout << "========================================" << endl;

    int memMB = leerMemoriaMB();
    int qSis = leerEntero("Cuanto del sistema (quantum, >= 1): ", 1, 1000000);
    int maxTam = leerEntero("Tamano maximo de proceso en KB (16 a " +
                            to_string(memMB * 1024) + "): ", 16, memMB * 1024);
    int maxCuanto = leerEntero("Cuanto maximo por proceso (>= 1): ", 1, 1000000);
    int vel = leerEntero("Velocidad: milisegundos por ciclo (0 a " +
                         to_string(VELOCIDAD_MAX_MS) + "): ", 0, VELOCIDAD_MAX_MS);

    cout << "\nAlgoritmo de colocacion de memoria:" << endl;
    cout << "  1. Mejor Ajuste" << endl;
    cout << "  2. Buddy System" << endl;
    int op = leerEntero("Selecciona una opcion (1 o 2): ", 1, 2);

    SimuladorSO sim(memMB, qSis, maxTam, maxCuanto, vel, static_cast<ModoAlgoritmo>(op),
                    semilla);

    sim.ejecutar();

    return 0;
}
