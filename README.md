# Floppy

El repositorio contiene dos aplicaciones independientes:

- **FloppyView**: interfaz WinUI para consultar juegos y unidades, y crear los archivos del floppy. Sus proveedores de juegos y dispositivos son la fuente de verdad para la interfaz.
- **FloppyLauncher**: proceso nativo en segundo plano que detecta conexiones y cambios de capacidad en unidades, valida `game.floppy` y `game.json`, y ejecuta el juego.

## Estructura

```text
src/
├── FloppyView/
│   └── FloppyView/       Interfaz, catálogos y escritura de la configuración
└── FloppyLauncher/       Monitor de unidades, validación y ejecución
installer/
└── FloppyLauncher.iss    Script del instalador Inno Setup
```

FloppyLauncher conserva un escáner interno de unidades para detectar cambios
mientras corre en segundo plano. No es un catálogo de juegos ni alimenta la
interfaz: el catálogo de juegos y la lista que se presenta al usuario viven en
FloppyView.

## Archivos del floppy

La raíz de la unidad debe contener:

```text
game.floppy
game.json
```

FloppyView genera esos dos archivos al crear la configuración. FloppyLauncher
los lee al detectar una unidad nueva o cuando cambia el medio/capacidad.

## Compilar FloppyView

Abrir `src/FloppyView/FloppyView.slnx` con Visual Studio. El proyecto genera
las bibliotecas nativas de sus proveedores y escritor para la arquitectura
seleccionada (x64, x86 o ARM64).

## Compilar FloppyLauncher

Desde una Developer Command Prompt for Visual Studio, en la raíz del
repositorio:

```bat
nmake /f Makefile
```

Para compilar y ejecutar el proceso en primer plano:

```bat
nmake /f Makefile run
```

El ejecutable se genera en `build\FloppyLauncher.exe`. El instalador se crea
compilando `installer\FloppyLauncher.iss` con Inno Setup; las rutas de entrada
de los ejecutables deben corresponder a las publicaciones locales actuales.
