# Estado de validación local

La secuencia ejecutable y la trazabilidad completa de extracción, fuentes, dependencias, aceptación C y consumidor R están en [`SECUENCIA_LOCAL_MACOS_R.md`](SECUENCIA_LOCAL_MACOS_R.md).

## Estado observado en esta sesión

| Puerta | Resultado | Alcance |
|---|---|---|
| C23 nativo, contrato y ejemplo | PASS, Linux x86_64/GCC 14 | Compilación directa con `scripts/validate_c23_quick.sh`. |
| ASan/UBSan | PASS con `ASAN_OPTIONS=detect_leaks=0` | LeakSanitizer no queda acreditado en este entorno. |
| Consumidor C compilado desde fuente | PASS | No sustituye el consumidor CMake enlazado contra instalación. |
| Puente R compilado como fuente C | PASS | R/Rscript no está instalado; aún no se cargó la biblioteca desde R. |
| CMake, CTest, instalación y consumidor CMake | Pendiente | CMake no está instalado en esta sesión. |
| RStudio sobre biblioteca instalada | Pendiente | Ejecutar en macOS/Linux local con el prefijo de esa misma máquina. |

La candidata no declara esos pasos pendientes como PASS. Los logs de la máquina local deben conservarse bajo el directorio `VALIDACION` elegido para cada ejecución.
