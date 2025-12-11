Sistema Logístico de Gestión de Lotes y Pedidos

👥 Autores
Angel Thomas Obando Caicedo
Emmanuel Mosquera Valencia

📘 Descripción del Proyecto

Este proyecto implementa un sistema logístico completo para la administración de:

Lotes de productos con fecha de vencimiento

Pedidos encolados en orden FIFO

Asignación de pedidos según disponibilidad

Árbol AVL para mantener los lotes ordenados y con búsqueda eficiente

Persistencia en archivo (data.txt) para guardar y cargar la información

El programa permite gestionar un inventario donde los lotes se reciben con una fecha de vencimiento, un nombre de producto y una cantidad. Los pedidos se asignan al lote más adecuado disponible, con opción de usar varios lotes si el stock es insuficiente.

El proyecto replica la estructura solicitada por el docente, integrando estructuras de datos avanzadas como:

Árbol AVL

Colas enlazadas

Recorridos en orden

Manejo de memoria dinámica

🚀 Funcionalidades Principales
✔️ 1. Recepción de Lotes

Permite ingresar:

Fecha de vencimiento (AAAAMMDD)

Nombre del producto

Cantidad disponible

Los lotes se insertan en el árbol AVL, permitiendo tener varios lotes con la misma fecha pero distinto producto.

✔️ 2. Registro de Pedidos

Al registrar un pedido, el sistema:

Encola los pedidos en el lote con stock disponible

Si un lote NO alcanza:

Pregunta al usuario si desea utilizar otro lote

Permite despachar pedidos parciales

Genera un ID único de pedido

✔️ 3. Búsqueda de Lotes

Permite consultar un lote ingresando:

Fecha

Producto
y muestra:

Stock

Lista de pedidos asociados

✔️ 4. Eliminación de Lotes

Elimina un lote completo:

Incluye eliminar la cola de pedidos asociada

Rebalancea el árbol AVL

✔️ 5. Cancelación de Pedidos

Permite cancelar un pedido buscando por ID:

Elimina el pedido de su cola

Devuelve la cantidad al stock del lote

Recorre el árbol hasta encontrarlo

✔️ 6. Guardar y Cargar Datos

Todo el sistema se guarda en data.txt, incluyendo:

Lotes

Stock

Pedidos

IDs generados

Al iniciar el programa, se cargan automáticamente.

✔️ 7. Reporte General

Muestra todos los lotes y pedidos mediante recorrido in-order, manteniendo los datos ordenados por vencimiento.

📂 Arquitectura del Código

El programa utiliza:

📌 Árbol AVL

Ordenado por (fecha, producto)

Inserción, búsqueda y eliminación balanceada

Garantiza eficiencia O(log n)

📌 Colas de Pedidos

Una cola por cada lote

Orden FIFO

Manejo con punteros dinámicos

📌 Persistencia

Guardado y lectura en texto plano

Formato propio de líneas separadas por |