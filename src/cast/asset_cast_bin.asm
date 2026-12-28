; sp.py asset: data/cast.bin
; symbol: cast_bin
; Written by sp.py asset add. Remove it with: sp.py asset remove cast_bin cast
; cast_bin is the first byte of data/cast.bin; cast_bin_size is its length in bytes.

SECTION BANK_39

PUBLIC _cast_bin
PUBLIC _cast_bin_size

_cast_bin:
    BINARY "../../data/cast.bin"
_cast_bin_end:

_cast_bin_size:
    defw _cast_bin_end - _cast_bin
