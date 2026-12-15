# Trazabilidad local de soporte · vMAR.PlanTray PT-H01

Esta secuencia sigue la forma operativa usada para vMAR.IdentSys: extracción protegida, hashes, inspección de fuentes y dependencias, aceptación nativa, consumidor R y actualización controlada de la carpeta local. PT-H01 declara `compile_dependencies=none` en `docs/dependencies.lock`. No se deben inventar prefijos de NumAlg, Opt u otros motores; son composiciones futuras, no dependencias enlazadas de esta candidata.

## 1. Preparar carpeta local y revisar procedencia

En Terminal macOS, después de descargar el ZIP a `Downloads`:

```bash
set -euo pipefail

ROOT="$HOME/Desktop/vMAR_Proyecto"
ZIP="$HOME/Downloads/vMAR.PlanTray_0.1.5_candidate.zip"
PLANTRAY="$ROOT/vMAR.PlanTray"
PRECHECK="$ROOT/Validacion_vMAR_PlanTray_PT_H01_preflight.log"

if [ -e "$PLANTRAY" ]; then
  echo "Detenido: ya existe $PLANTRAY; no se sobrescribió."
  exit 2
fi
test -f "$ZIP" || {
  echo "No se encontró el ZIP descargado: $ZIP"
  exit 2
}
mkdir -p "$ROOT"
if [ -e "$PRECHECK" ]; then
  echo "Detenido: ya existe el preflight $PRECHECK; elija otro nombre."
  exit 2
fi
exec > >(tee "$PRECHECK") 2>&1

unzip -q "$ZIP" -d "$ROOT"
cd "$PLANTRAY"
shasum -a 256 -c SHA256SUMS

printf '\n=== Herramientas locales ===\n'
sw_vers -productVersion
clang --version | sed -n '1p'
cmake --version | sed -n '1p'
if command -v Rscript >/dev/null 2>&1; then
  Rscript --version 2>&1
else
  echo "Rscript no instalado; la puerta nativa C puede ejecutarse, R queda pendiente."
fi

printf '\n=== vMAR.PlanTray ===\n'
grep -n '^project(vmar_plantray' CMakeLists.txt
printf 'Ruta: %s\n' "$PLANTRAY"

printf '\n=== Dependencias de compilación declaradas ===\n'
grep -n '^compile_dependencies=' docs/dependencies.lock
if grep -nE '^[[:space:]]*find_package\(' CMakeLists.txt; then
  echo "Revisar: se encontró un find_package en el CMake principal."
  exit 2
else
  echo "CMake principal: sin paquetes vMAR externos requeridos."
fi
cat docs/dependencies.lock

printf '\n=== Metadatos Git del ZIP ===\n'
if [ -e .git ]; then
  git status --short --branch
  git rev-parse HEAD
else
  echo "Sin .git dentro del ZIP, como corresponde a una carpeta candidata fuente."
fi
```

El resultado del preflight queda en `Validacion_vMAR_PlanTray_PT_H01_preflight.log`. La fuente debe indicar versión CMake 0.1.5, integridad `OK` y ninguna dependencia CMake externa para H01.

## 2. Aceptación nativa macOS

Crear un directorio nuevo para la evidencia. El script rechaza una ruta existente y conserva los logs parciales si una puerta falla.

```bash
ROOT="$HOME/Desktop/vMAR_Proyecto"
PLANTRAY="$ROOT/vMAR.PlanTray"
VALIDACION="$ROOT/Validacion_vMAR_PlanTray_PT_H01"

if [ -e "$VALIDACION" ]; then
  echo "Detenido: ya existe $VALIDACION; los resultados no se sobrescribieron."
  exit 2
fi

bash "$PLANTRAY/scripts/validate_macos.sh" "$VALIDACION"
```

En orden, se registran configuración Release, compilación, CTest, configuración y CTest ASan/UBSan, instalación aislada, consumidor CMake externo, ejecución del consumidor, símbolos públicos y hashes. No se pasan prefijos NumAlg/Opt porque no son dependencias PT-H01.

## 3. Consumidor RStudio

Ejecutar solo después de completar la aceptación nativa en la misma máquina macOS. El adaptador R enlaza la biblioteca compartida instalada por el paso anterior.

```r
ROOT <- "/Users/rubenmorevalencia/Desktop/vMAR_Proyecto"
PLANTRAY <- file.path(ROOT, "vMAR.PlanTray")
VALIDACION <- file.path(ROOT, "Validacion_vMAR_PlanTray_PT_H01")

setwd(PLANTRAY)
Sys.setenv(
  PLANTRAY_PREFIX = file.path(VALIDACION, "install"),
  PLANTRAY_EVIDENCE_DIR = VALIDACION
)
source("reference/run_in_RStudio_PlanTray_H01.R", encoding = "UTF-8")
```

Ejecutar este bloque como una sola etapa y detenerse para revisar la salida antes de continuar. Debe aparecer `R CMD SHLIB: PASS` y luego `R consumer: PASS`. El recibo `R_CONSUMER_PASS.txt` y `RESULTADO.txt` registran el resultado. El script conserva `R_CMD_SHLIB.stdout.log` y `R_CMD_SHLIB.stderr.log` en la carpeta de evidencia; si falla, detenerse y revisar ambos logs antes de cualquier otro paso. No repetir la aceptación nativa si el código C, el contrato y la configuración de compilación no cambiaron. Este paso verifica consumo R de la biblioteca instalada; no crea un paquete R.

## Linux C23

En Linux se siguen los mismos pasos 1 y 2, sustituyendo la verificación de herramientas por `uname -a`, `gcc --version`, `cmake --version` y `Rscript --version` (si está instalado). Ejecutar:

```bash
ROOT="$HOME/vMAR_Proyecto"
PLANTRAY="$ROOT/vMAR.PlanTray"
VALIDACION="$ROOT/Validacion_vMAR_PlanTray_PT_H01"
bash "$PLANTRAY/scripts/validate_linux.sh" "$VALIDACION"
```

Para R en Linux, ejecutar el mismo script R con `PLANTRAY_PREFIX="$VALIDACION/install"` y `PLANTRAY_EVIDENCE_DIR="$VALIDACION"`. La biblioteca debe haberse compilado en ese mismo Linux; no cargar un `.so` Linux desde macOS ni un `.dylib` macOS desde Linux.

## 4. Actualizar la carpeta local para preparar publicación

Tras revisar las puertas, descargar la versión que se vaya a publicar. Antes de reemplazar los archivos de la carpeta local, detenerse si hay cambios Git sin guardar. Esta operación actualiza la copia fuente; no crea repositorio remoto, commit, tag ni publicación.

```bash
set -euo pipefail

ROOT="$HOME/Desktop/vMAR_Proyecto"
ZIP="$HOME/Downloads/vMAR.PlanTray_0.1.5_candidate.zip"
PLANTRAY="$ROOT/vMAR.PlanTray"

test -d "$PLANTRAY" || { echo "No se encontró la carpeta local: $PLANTRAY"; exit 2; }
test -f "$ZIP" || { echo "No se encontró el ZIP descargado: $ZIP"; exit 2; }
if [ -e "$PLANTRAY/.git" ] && [ -n "$(git -C "$PLANTRAY" status --porcelain)" ]; then
  echo "Detenido: hay cambios locales sin guardar; no se sobrescribió la carpeta."
  exit 2
fi
if [ -f "$PLANTRAY/SHA256SUMS" ]; then
  (cd "$PLANTRAY" && shasum -a 256 -c SHA256SUMS >/dev/null) || {
    echo "Detenido: la fuente local difiere de su manifiesto; no se sobrescribió."
    exit 2
  }
fi

unzip -o -q "$ZIP" -d "$ROOT"
cd "$PLANTRAY"
shasum -a 256 -c SHA256SUMS
grep -n '^project(vmar_plantray' CMakeLists.txt
cat docs/dependencies.lock
if [ -e .git ]; then git status --short --branch; else echo "Aún no hay repositorio Git local."; fi
```

Para esta corrección de la candidata 0.1.5, el código C y el ABI de la biblioteca no cambiaron: tras actualizar la carpeta, se puede repetir directamente el paso 3 de R usando el `install` ya generado por PT-H01. La puerta nativa completa se repite cuando cambie el código C, el contrato o la configuración de compilación. Una corrección de script o documentación no crea por sí sola una nueva versión de implementación ni un hito. El manifiesto acredita identidad de los archivos; los logs acreditan las puertas que realmente se ejecutaron.
