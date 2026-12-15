# SPEC-14 · vMAR.PlanTray · MP-F9 / H01 candidato

## Propósito

Generar una referencia temporal polinómica de quinto grado en coordenadas escalares configurables, que conecte posición, velocidad y aceleración iniciales con las finales en una duración declarada por el consumidor. H01 cubre una primitiva analítica reutilizable, revisión rápida muestreada y comprobación adaptativa con cotas de Bernstein para certificar las restricciones matemáticas declaradas. No afirma que MP-F9 esté completo.

## Trazabilidad rectora

| Fuente | Directiva | Decisión H01 |
|---|---|---|
| Plan Maestro, MP-F9 | Planificación geométrica/temporal; factibilidad, límites, continuidad y obstáculos; SPEC-14 y composición futura con SPEC-08. | Referencia de orden 5 con duración y condiciones de frontera explícitas; evaluación de `q`, `dq`, `ddq`, `jerk`; cotas por coordenada; cajas prohibidas revisadas por intervalos y también sobre malla uniforme. |
| Directiva DEH, H05/H09/H11 | Reutilizar operadores geométricos/cinemáticos; conservar Contact y Hybrid como propiedades especializadas; entregar referencias factibles a CtrlMov. | Núcleo sin dependencias directas. No modela cuerpo/robot ni sustituye Contact. El contrato del candidato devuelve referencias evaluables para un consumidor, incluido CtrlMov mediante adaptador posterior. |
| CtrlMov, SPEC-08 | El controlador recibe la referencia y ejecuta seguimiento; no planifica trayectoria. | No se modifica CtrlMov ni se integra aquí. |

## Contrato matemático

Para cada coordenada, se construye `q(s)=c0+c1*s+...+c5*s^5`, `s=t/T`, imponiendo `q`, `dq/dt` y `d²q/dt²` en ambos extremos. La solución es única para `T>0`. La API evalúa posición, velocidad, aceleración y jerk. `n` es independiente de cualquier dimensión de estado/control y el paquete no fija una cantidad máxima de coordenadas.

La comprobación rápida acepta cotas opcionales de posición, velocidad absoluta y aceleración absoluta, además de cajas cerradas prohibidas en el mismo espacio de coordenadas. La revisión por intervalos transforma cada subtramo a base de Bernstein y usa el casco convexo de sus coeficientes como cota de posición, velocidad y aceleración. Si las cotas no alcanzan para demostrar factibilidad o separación de las cajas, subdivide el intervalo. Devuelve incertidumbre, sin declarar factible, si alcanza la profundidad o el presupuesto de intervalos.

## Límites explícitos

- La duración se entrega; H01 no busca automáticamente el menor tiempo ni reescala el plan.
- La revisión de malla fija es discreta y puede omitir infracciones entre muestras. La revisión adaptativa cubre el intervalo completo del polinomio para los límites y cajas declarados, con redondeo exterior IEEE y sin compilación `fast-math`; no cubre geometría de cuerpos físicos.
- Las cajas están expresadas en las coordenadas planificadas; no representan geometría de eslabones ni obstáculos en el espacio de trabajo.
- No implementa rutas alrededor de obstáculos, optimización de coste, planificación multi-segmento, continuidad entre segmentos, SE(3), cinemática inversa, dinámica, contacto, restricciones híbridas ni controlador.
- La evaluación matemática de una quíntica de frontera no prueba que sea físicamente ejecutable.

## Dependencias y composición

H01 no enlaza `vMAR.Opt`, `GeoAlgSpa`, `CinEstArt`, `Contact` ni `CtrlMov`: la primitiva es cerrada y analítica, y no se requieren sus operadores para esta interfaz. La relación de consumo futuro se conserva como composición/adaptador. No se modifica el grafo D05. Para H02, primero debe definirse una representación de pose y geometría con su proveedor y versión/commit exactos; la evitación real de colisiones requerirá un contrato de cinemática/Contact y validación continua o conservadora. Opt se incorporará solo si una decisión de planificación optimizada lo justifica.

## Requisitos del candidato

| ID | Requisito | Evidencia en el paquete |
|---|---|---|
| PT-H01-01 | Interpolar `q`, `dq`, `ddq` en ambos extremos | `vmar_plantray_quintic_evaluate` |
| PT-H01-02 | Evaluar `q`, `dq`, `ddq` y jerk en tiempo interior | API pública y ejemplo |
| PT-H01-03 | Dimensión explícita, memoria caller-owned, sin estado global | API; workspace solo para revisión muestreada |
| PT-H01-04 | Rechazar argumentos, tiempo y datos no finitos | Estados documentados |
| PT-H01-05 | Revisar cotas escalares y cajas prohibidas declaradas sobre malla | `vmar_plantray_quintic_check_sampled` |
| PT-H01-06 | Acotar continuamente posición, velocidad y aceleración con subdivisión adaptativa | `vmar_plantray_quintic_check_interval` |
| PT-H01-07 | Distinguir infracción encontrada de factibilidad inconclusa | `ERR_INFEASIBLE`, `ERR_UNCERTAIN`, informe de intervalo |

El paquete es una candidata local de implementación. CMake compila la librería y el ejemplo. Aún no se declara aceptación, compatibilidad ABI estable, validación macOS/R/Python, integración, publicación, commit ni etiqueta.
