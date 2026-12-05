#include <time.h>
#include <stdio.h>
#include <stdlib.h>

/**
 * mbedtls.lib and mbedcrypto.lib were pre-compiled with /MD (MultiThreadedDLL).
 * CoreKitVerification is compiled with /MT (MultiThreaded) to match gtest.lib.
 * This mixing causes unresolved external references for __imp_xxx functions, 
 * which are DLL-import pointers to standard CRT functions. 
 * This shim defines those pointers to point to local /MT static functions,
 * satisfying the linker and avoiding a runtime DLL dependency issue.
 */

extern "C" {

    __time64_t mbed_shim_time64(__time64_t* t) {
        return _time64(t);
    }

    int mbed_shim_rand() {
        return rand();
    }

    char* mbed_shim_fgets(char* s, int n, FILE* f) {
        return fgets(s, n, f);
    }

    int mbed_shim_ferror(FILE* f) {
        return ferror(f);
    }

    double mbed_shim_difftime64(__time64_t t1, __time64_t t0) {
        return _difftime64(t1, t0);
    }
    
    void mbed_shim_rewind(FILE* f) {
        rewind(f);
    }

    // Export the DLL import pointers expected by the /MD compiled mbedtls/libssh2 objects
    void* __imp__time64 = (void*)mbed_shim_time64;
    void* __imp_rand   = (void*)mbed_shim_rand;
    void* __imp_fgets  = (void*)mbed_shim_fgets;
    void* __imp_ferror = (void*)mbed_shim_ferror;
    void* __imp__difftime64 = (void*)mbed_shim_difftime64;
    void* __imp_rewind = (void*)mbed_shim_rewind;

}
