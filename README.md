Estación de monitoreo USB (C + MASM)

Proyecto de la Unidad 4 (Programación de dispositivos) para la materia Lenguajes de Interfaz (SCC-1014) del TecNM Campus Culiacán.

Integrantes

Edith Alessandra Gomez Sanchez

Sahory Estrada Trejo

Angel David Quiñonez Figueroa

Profesor: Dr. José Luis Medina Jiménez

¿Qué hace el programa?

Es una aplicación de consola hecha en C y ensamblador MASM (x86 de 32 bits) usando Irvine32. Cuando conectas una memoria USB, el programa la detecta solo, revisa si tiene el archivo sensor.ini, lee las temperaturas de lecturas.csv, las va mostrando en pantalla cada cierto tiempo y al terminar guarda los resultados en resultados.csv dentro de la misma memoria.


Cómo compilarlo en Visual Studio

Crea un proyecto vacío de C++ en plataforma x86 (Win32) y activa masm(.targets, .props) en dependencias de compilación.

Agrega main.c y codigo.asm en Archivos de origen.

Ten la carpeta Irvine en C:\Irvine y configúrala en las propiedades del proyecto:

MASM → General → Include Paths: C:\Irvine

Vinculador → General → Directorios de bibliotecas adicionales: C:\Irvine

Vinculador → Entrada → Dependencias adicionales: Irvine32.lib;kernel32.lib;user32.lib;

Vinculador → Avanzadas → La imagen tiene controladores de excepciones seguros: No (/SAFESEH:NO)

Compila con Ctrl + Shift + B y ejecuta con Ctrl + F5 teniendo la USB desconectada al inicio.
