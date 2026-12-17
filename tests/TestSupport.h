#pragma once

// Mini marco de pruebas, sin dependencias externas.
//   CHECK(cond)              -> falla si cond es falsa
//   CHECK_EQ(actual, esperado)
//   RUN_TEST(funcion)        -> ejecuta una funcion de prueba
//   return testsupport::finish("nombre");   -> resumen y codigo de salida

#include <iostream>

namespace testsupport {

inline int& checkCount() {
    static int n = 0;
    return n;
}

inline int& failureCount() {
    static int n = 0;
    return n;
}

inline bool checkTrue(bool condition, const char* text, const char* file, int line) {
    ++checkCount();
    if (!condition) {
        ++failureCount();
        std::cerr << "  FALLO " << file << ":" << line << "  se esperaba verdadero: " << text << "\n";
    }
    return condition;
}

template <typename A, typename B>
bool checkEqual(const A& actual, const B& expected, const char* text, const char* file, int line) {
    ++checkCount();
    const bool equal = (actual == expected);
    if (!equal) {
        ++failureCount();
        std::cerr << "  FALLO " << file << ":" << line << "  " << text << " = " << actual
                  << ", se esperaba " << expected << "\n";
    }
    return equal;
}

inline int finish(const char* suiteName) {
    std::cout << suiteName << ": " << (checkCount() - failureCount()) << " de " << checkCount()
              << " comprobaciones correctas\n";
    if (failureCount() == 0) {
        std::cout << suiteName << ": TODO CORRECTO\n";
        return 0;
    }
    std::cout << suiteName << ": HAY " << failureCount() << " FALLOS\n";
    return 1;
}

}  // namespace testsupport

#define CHECK(cond) testsupport::checkTrue((cond), #cond, __FILE__, __LINE__)
#define CHECK_EQ(actual, expected) \
    testsupport::checkEqual((actual), (expected), #actual, __FILE__, __LINE__)
#define RUN_TEST(fn)                              \
    do {                                          \
        std::cout << "[prueba] " << #fn << "\n"; \
        fn();                                     \
    } while (0)
