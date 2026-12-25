# makefile - OVPNTAP.OS2, the virtual Ethernet driver (16-bit OS/2, Open Watcom wmake)
CF = -zq -bt=os2 -ms -3 -s -zu -zl -zdp -zff -zgf -w4 -we -osr -i=$(%WATCOM)\h
HF = -zq -bt=nt -za99 -w1 -dHOST_TEST -i=$(%WATCOM)\h -i=$(%WATCOM)\h\nt
B  = ..\build\driver

all : ..\ovpntap.os2 .symbolic

..\ovpntap.os2 : $(B)\devhdr.obj $(B)\ovpntap.obj $(B)\config.obj
  wlink op q system os2 physdevice name $@ op map=$(B)\ovpntap.map,nodefaultlibs,eliminate,internalrelocs &
    file {$(B)\devhdr.obj $(B)\ovpntap.obj $(B)\config.obj} library $(%WATCOM)\lib286\os2\os2.lib

$(B)\devhdr.obj : devhdr.asm
  wasm -q -fo=$@ devhdr.asm
$(B)\ovpntap.obj : ovpntap.c ovpntap.h ndis2.h
  wcc $(CF) -fo=$@ ovpntap.c
$(B)\config.obj : config.c ovpntap.h ndis2.h
  wcc $(CF) -fo=$@ config.c

# runs the driver's logic on Windows
test : $(B)\taptest.exe .symbolic
  $(B)\taptest.exe
$(B)\taptest.exe : taptest.c ovpntap.c config.c ovpntap.h ndis2.h
  wcc386 $(HF) -fo=$(B)\taptest.obj taptest.c
  wcc386 $(HF) -fo=$(B)\cfgt.obj config.c
  wlink op q system nt name $@ file {$(B)\taptest.obj $(B)\cfgt.obj}
