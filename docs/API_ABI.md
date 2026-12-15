# API/ABI candidata · PT-H01

La API experimental C23 está en `include/vmar_plantray/plantray.h`. El número de dimensión se entrega por llamada. Los arreglos son de `double` y el consumidor conserva su propiedad. `vmar_plantray_quintic_check_sampled` recibe un workspace de al menos `4*n` valores: posición, velocidad, aceleración y jerk de la muestra activa. `vmar_plantray_quintic_check_interval` usa `6*n` valores para cotas inferiores/superiores de posición, velocidad y aceleración.

En la revisión por intervalos, `VMAR_PLANTRAY_ERR_INFEASIBLE` indica una violación encontrada al evaluar un punto; `VMAR_PLANTRAY_ERR_UNCERTAIN` significa que la cota no permitió probar ni refutar factibilidad dentro del límite configurado. Solo `VMAR_PLANTRAY_OK` significa que las restricciones y cajas declaradas quedaron cubiertas por las cotas. Los demás estados representan argumentos, dimensiones, entradas no finitas, tiempo inválido, memoria de trabajo insuficiente, desbordamiento o resultado numérico no finito. El contrato es experimental; no se declara ABI estable.

El llamador debe evitar solapamiento entre los cuatro vectores de salida de la evaluación y entre estos y los datos de entrada. `q_lower`/`q_upper` deben suministrarse como pareja. Las cotas de velocidad/aceleración son positivas y absolutas. Las cajas prohibidas son inclusivas y se expresan en las mismas coordenadas de planificación.

La cota por intervalos requiere semántica IEEE 754 y no debe compilarse con opciones `fast-math`. Certifica el polinomio y cajas en coordenadas, no la distancia entre cuerpos geométricos. Todas las magnitudes y unidades pertenecen al sistema de coordenadas definido por el consumidor. El tiempo debe usar una unidad coherente con velocidad, aceleración y jerk. No hay conversión de unidades.
