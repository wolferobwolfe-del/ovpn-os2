; devhdr.asm - device header, segment order and DevHelp pointer
;
; Derived from adevhdr.asm and devseg.asm of nveth, the NVIDIA NDIS driver for
; OS/2, Copyright (C) 2007 nickk.  GNU GPL, version 2 or (at your option) any
; later version.  NO WARRANTY.
        .386p
        .seq

_HEADER   segment word public use16 'DATA'
_HEADER   ends
CONST     segment word public use16 'DATA'
CONST     ends
CONST2    segment word public use16 'DATA'
CONST2    ends
_DATA     segment word public use16 'DATA'
_DATA     ends
_BSS      segment word public use16 'BSS'
_BSS      ends
_ENDDS    segment word public use16 'ENDDS'
_ENDDS    ends
_TEXT     segment word public use16 'CODE'
_TEXT     ends
_ENDCS    segment word public use16 'CODE'
_ENDCS    ends

DGROUP    group _HEADER, CONST, CONST2, _DATA, _BSS, _ENDDS
CGROUP    group _TEXT, _ENDCS

_HEADER   segment
          extrn Strategy_ : near
          public _DevProtCS, _DevProtDS
          dd 0FFFFFFFFh         ; next header
          dw 0C980h             ; character, IOCtl, open/close, level 3
          dw Strategy_
          dw 0                  ; no IDC entry
          db 'OVPNET$ '
_DevProtCS dw 0
_DevProtDS dw 0
          dw 0, 0               ; real mode CS and DS
          dd 00000011h          ; IOCtl2 packets, INIT_COMPLETE
_HEADER   ends

_DATA     segment
          public _Device_Help
_Device_Help dd 0
_DATA     ends

_ENDDS    segment
          public _EndOfData
_EndOfData db 0
_ENDDS    ends

_ENDCS    segment
          public EndOfCode_
EndOfCode_ db 0CCh
_ENDCS    ends
          end
