; ==============================================================================
; Modulo: hardware_consola.asm
; Proyecto Unidad 4: Estacion de monitoreo (Programacion Hibrida C + MASM)
; Convencion de llamada: STDCALL (x86 32 bits) + Biblioteca Irvine32
; ==============================================================================

INCLUDE Irvine32.inc

.data
    tituloApp       BYTE "=== ESTACION DE MONITOREO USB (HIBRIDO C + MASM) ===", 0
    subtituloApp    BYTE "Estado del sistema:", 0
    espaciosLimpiar BYTE 68 DUP(' '), 0

.code

; ------------------------------------------------------------------------------
; InicializarConsola
; Limpia la consola y dibuja los encabezados fijos usando Gotoxy y SetTextColor.
; ------------------------------------------------------------------------------
InicializarConsola PROC
    call Clrscr

    mov eax, 07h            ; Gris claro (7) sobre negro (0)
    call SetTextColor

    mov dl, 2               ; Columna X = 2
    mov dh, 1               ; Fila Y = 1
    call Gotoxy
    mov edx, OFFSET tituloApp
    call WriteString

    mov dl, 2               ; Columna X = 2
    mov dh, 3               ; Fila Y = 3
    call Gotoxy
    mov edx, OFFSET subtituloApp
    call WriteString

    ret
InicializarConsola ENDP

; ------------------------------------------------------------------------------
; MostrarEstadoConsola
; Limpia el renglon fijo (2, 5) para eliminar caracteres sobrantes de mensajes
; largos y escribe el nuevo mensaje con su atributo de color.
; ------------------------------------------------------------------------------
MostrarEstadoConsola PROC,
    pMensaje:PTR BYTE,
    atributoColor:DWORD

    ; Limpiar campo completo en negro
    mov eax, 07h
    call SetTextColor
    mov dl, 2
    mov dh, 5
    call Gotoxy
    mov edx, OFFSET espaciosLimpiar
    call WriteString

    ; Posicionar cursor en (2, 5) y escribir mensaje con el color requerido
    mov eax, atributoColor
    call SetTextColor
    mov dl, 2
    mov dh, 5
    call Gotoxy
    mov edx, pMensaje
    call WriteString

    ret
MostrarEstadoConsola ENDP

; ------------------------------------------------------------------------------
; DetectarNuevaUnidad
; Aisla bits que pasaron de 0 a 1 (currMask AND NOT prevMask) y usa BT para
; localizar el indice de bit (0..25 -> 'A'..'Z') de la nueva unidad.
; Devuelve en EAX el indice de bit o -1 si no hay unidad nueva.
; ------------------------------------------------------------------------------
DetectarNuevaUnidad PROC,
    prevMask:DWORD,
    currMask:DWORD

    mov eax, currMask
    mov edx, prevMask
    not edx
    and eax, edx

    test eax, eax
    jz SinNuevaUnidad

    xor ecx, ecx            ; ECX = bit 0 ('A') hasta bit 25 ('Z')
BuscarBitEncendido:
    cmp ecx, 26
    jge SinNuevaUnidad

    bt eax, ecx             ; Prueba el bit ECX en EAX (copia a bandera CF)
    jc UnidadEncontrada

    inc ecx
    jmp BuscarBitEncendido

UnidadEncontrada:
    mov eax, ecx            ; Retorna indice de bit en EAX
    ret

SinNuevaUnidad:
    mov eax, -1             ; Retorna -1 si no hubo cambios
    ret
DetectarNuevaUnidad ENDP

; ------------------------------------------------------------------------------
; UnidadSigueConectada
; Verifica mediante BT si el bit de la unidad activa sigue encendido.
; Devuelve en EAX: 1 si sigue conectada, 0 si ya fue retirada.
; ------------------------------------------------------------------------------
UnidadSigueConectada PROC,
    currMask:DWORD,
    bitIndex:DWORD

    mov eax, currMask
    mov ecx, bitIndex
    bt eax, ecx
    jc SigueActiva

    xor eax, eax
    ret

SigueActiva:
    mov eax, 1
    ret
UnidadSigueConectada ENDP

END