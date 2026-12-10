# Floppy Launcher

Floppy Launcher es una aplicación nativa para Windows dividida en dos
ejecutables: uno permanece en segundo plano para detectar unidades y ejecutar
juegos, y otro permite crear floppies desde una interfaz de consola.

Actualmente utiliza eventos de Windows (`WM_DEVICECHANGE`) y no realiza polling. La aplicación mantiene una ventana invisible y espera mensajes mediante `GetMessage()`.

## Estructura

```text
src/
├── aplicacion/       Controllers y orquestación de flujos
├── crear/             Punto de entrada del creador
├── entrada/          Ventana Win32, consola y eventos de dispositivos
├── dominio/          Juego, floppy y validadores
├── ejecucion/        Factory y launchers
├── catalogo/          Proveedores de juegos locales
├── memorias/          Catálogo de memorias externas
├── creacion/          Builders de JSON y escritura del floppy
└── infraestructura/  Logger
```

El flujo de creación se coordina desde `CrearController`. Primero selecciona
un juego mediante `CatalogController`, después selecciona una memoria externa
mediante `MemoriaController` y finalmente ejecuta `crear`. Por ahora esa
acción genera `game.json` mediante un builder específico, crea `game.floppy`
y escribe ambos archivos en la memoria seleccionada. Si ya existen, reemplaza
únicamente esos dos archivos; no borra otros datos de la memoria.

## Catálogo local de juegos

`GameCatalog` consulta los proveedores disponibles y devuelve una lista común
de `JuegoLocal`. Actualmente incluye Steam y Microsoft Store, sin descargar
datos ni utilizar Internet.

Cada juego puede contener:

- `id`: identificador local del juego o paquete.
- `nombre`: nombre visible.
- `origen`: `steam` o `microsoft_store`.
- `rutaInstalacion`: carpeta local instalada, si está disponible.
- `rutaImagen`: imagen local encontrada, si existe.

Ejemplo de uso:

```cpp
GameCatalog catalogo;
const auto juegos = catalogo.obtenerJuegos();

for (const auto& juego : juegos)
{
    // juego.nombre, juego.origen y juego.rutaImagen
}
```

El proveedor de Microsoft Store enumera paquetes instalados que no sean de
tipo framework; todavía será necesario filtrar cuáles son juegos cuando
conectemos el catálogo con una interfaz.

## Archivos del floppy

La raíz de la unidad debe contener:

```text
game.floppy
game.json
```

Ejemplo de `game.json` para Steam:

```json
{
  "name": "Celeste",
  "steam_appid": 504230,
  "launcher": "steam",
  "version": 1,
  "game_storage": {
    "type": "installed",
    "relative_path": null
  }
}
```

## Requisitos

- Windows 10/11
- Visual Studio Build Tools con `Desktop development with C++`
- Developer Command Prompt for Visual Studio
- Visual Studio Code con la extensión `C/C++` de Microsoft

## Comandos

Ejecutar desde una Developer Command Prompt, en la raíz del proyecto.

Compilar:

```bat
nmake /f Makefile
```

Compilar y ejecutar el proceso de ejecución:

```bat
nmake /f Makefile run
```

Compilar y ejecutar el creador:

```bat
nmake /f Makefile run-crear
```

Limpiar artefactos generados:

```bat
nmake /f Makefile clean
```

Limpiar y recompilar:

```bat
nmake /f Makefile rebuild
```

Crear una versión dejando únicamente el ejecutable dentro de `build/`:

```bat
nmake /f Makefile release
```

Seleccionar un juego y una memoria para crear un floppy:

```bat
build\FloppyLauncherCreator.exe
```

Ejecutar el launcher y esperar eventos de dispositivos:

```bat
build\FloppyLauncher.exe
```

Los ejecutables se generan en:

```text
build\FloppyLauncher.exe
build\FloppyLauncherCreator.exe
```

El log se genera junto al ejecutable:

```text
build\floppy_launcher.log
```
