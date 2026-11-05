push r31
mv r31 __exception_vectors__
sevt r31
pop r31
jmp _start

; Seven 64-bit handler addresses, in the exception-code order used by SEVT.
__exception_vectors__:
    __exception_dz_handler__
    __exception_ili_handler__
    __exception_pmw_handler__
    __exception_pmr_handler__
    __exception_pmx_handler__
    __exception_sof_handler__
    __exception_pe_handler__

__exception_dz_handler__:
    hlt
__exception_ili_handler__:
    hlt
__exception_pmw_handler__:
    hlt
__exception_pmr_handler__:
    hlt
__exception_pmx_handler__:
    hlt
__exception_sof_handler__:
    hlt
__exception_pe_handler__:
    hlt