# Sistema de Control Docente · ESPE

Proyecto de **Estructura de Datos** (ESPE). Registra docentes, materias y cursos (NRC),
controla la asistencia de los profesores y calcula tablas de pagos en días laborables.
Todo se apoya en estructuras de datos programadas a mano:

| Estructura | Archivo | Dónde se usa |
|---|---|---|
| Lista doblemente enlazada | `src/estructuras/ListaDoble.h` | Almacén principal de docentes, materias, cursos y asistencias |
| Tabla hash (djb2 + encadenamiento) | `src/estructuras/TablaHash.h` | Búsqueda O(1) de docentes por cédula y cursos por NRC |
| QuickSort (mediana de tres, Lomuto) | `src/estructuras/Ordenamiento.h` | Todos los listados ordenados |
| Búsqueda binaria | `src/estructuras/BusquedaBinaria.h` | NRC y prefijos de apellido sobre arreglos ordenados |
| Cola de prioridad (montículo binario) | `src/estructuras/ColaPrioridad.h` | Corazón de Dijkstra |
| Grafo ponderado + **Dijkstra** | `src/estructuras/Grafo.h` | Ruta más corta en el campus, con ventana gráfica animada |
| Árbol n-ario | `src/estructuras/ArbolNario.h` | Jerarquía Docentes / Horario / Materias |

## Compilar y ejecutar (Linux)

Requisitos: `g++` con C++17, `make`, SDL2 y Pango/Cairo para la ventana del grafo
(en Arch/CachyOS: `sudo pacman -S base-devel sdl2-compat pango`).

```bash
make          # compila -> bin/control-docente
make run      # compila y ejecuta
make test     # compila y corre las pruebas unitarias
make clean    # borra lo compilado
```

> El programa se ejecuta **desde la raíz del proyecto**, porque lee y guarda los datos en `datos/`.

En **VS Code**: `Ctrl+Shift+B` compila, `F5` depura con gdb y
*Terminal → Run Task* tiene “Ejecutar Control Docente” y “Pruebas unitarias”.

## Estructura del proyecto

```
Trabajo-Final/
├── Makefile
├── datos/                  archivos de texto (CSV) que usa el programa
│   ├── profesores.txt      cedula,nombres,apellidos
│   ├── materias.txt        codigo,nombre,creditos
│   ├── cursos.txt          nrc,materia,cedula,DIA,inicioMin,finMin,bloque
│   ├── asistencias.txt     fecha,hora,cedula,nrc,ENTRADA|SALIDA,estado   (se crea solo)
│   ├── feriados.txt        inicio,fin,descripcion  (días libres agregados)
│   └── campus.txt          P,codigo,nombre  /  C,origen,destino,metros
├── src/
│   ├── main.cpp
│   ├── estructuras/        estructuras de datos genéricas
│   ├── modelo/             Profesor, Materia, Aula, RegistroAsistencia, IntervaloHorario
│   ├── servicios/          validaciones, reloj, calendario laboral, pagos, mapa del campus
│   ├── interfaz/           pantalla, colores, tablas, menús y lectura del teclado
│   └── controladores/      una parte del Controlador por cada área del sistema
├── pruebas/                pruebas unitarias (mini framework propio)
└── Diagrama UML/
```

## Capas

```mermaid
classDiagram
    direction LR
    class Controlador {
      -ListaDoble~Profesor~ profesores
      -ListaDoble~Aula~ cursos
      -TablaHash~Profesor*~ indiceProfesores
      -TablaHash~Aula*~ indiceCursos
      -MapaCampus campus
      -CalendarioLaboral calendario
      +iniciar()
    }
    class MapaCampus {
      -Grafo grafo
      +ruta(origen, destino) RutaCampus
      +distanciasDesde(origen) ResultadoDijkstra
    }
    class Grafo {
      -vector~vector~Arista~~ adyacencia
      -TablaHash~int~ indice
      +dijkstra(origen) ResultadoDijkstra
    }
    class ColaPrioridad~T~ {
      -vector monticulo
      +insertar(valor, prioridad)
      +extraerMinimo() T
    }
    class EscenaGrafo
    class VentanaGrafo
    class VentanaArbol
    class ProcesoVentana
    class Menu
    class Pantalla
    class Tabla
    class Entrada
    Controlador --> MapaCampus
    Controlador --> VentanaGrafo
    VentanaGrafo --> EscenaGrafo
    VentanaGrafo ..> ProcesoVentana : fork
    VentanaArbol ..> ProcesoVentana : fork
    Controlador --> VentanaArbol
    EscenaGrafo --> Grafo
    Controlador --> Menu
    Controlador --> Tabla
    MapaCampus --> Grafo
    Grafo ..> ColaPrioridad : usa en Dijkstra
    Grafo --> TablaHash
    Menu ..> Entrada
    Menu ..> Pantalla
```

- **modelo** solo guarda datos y reglas pequeñas (por ejemplo, si un horario se cruza con otro).
- **estructuras** no saben nada del sistema: son plantillas reutilizables.
- **servicios** resuelven problemas concretos (validar una cédula, calcular feriados, rutas del campus).
- **interfaz** decide cómo se ve todo; ninguna otra capa escribe colores ni bordes.
- **controladores** unen todo: leen la opción del usuario, usan las estructuras y muestran el resultado.

## Ventanas gráficas

- **Plano del campus** (*Grafos y Dijkstra*): *Ruta más corta* muestra el plano con los caminos, sus metros y la ruta más corta pintada, junto con el recorrido
  tramo por tramo y la distancia total. La posición de cada lugar está en `datos/campus.txt`
  (`P,codigo,nombre,x,y`, de 0 a 100) y sigue de forma aproximada la distribución del campus
  Sangolquí de la ESPE, con la Av. General Rumiñahui al oeste.
- **Árbol n-ario** (*Árbol n-ario → Ver la jerarquía* o *Buscar*): el árbol se dibuja de izquierda a
  derecha. Un clic en un nodo abre o cierra sus ramas; la rueda o arrastrar mueve la vista;
  `A` abre todo y `C` lo cierra. En una búsqueda, las coincidencias se resaltan.

Cada ventana corre en un proceso hijo (`fork`) con su propia partición de memoria, así el menú de la
consola sigue disponible. `Esc` cierra la ventana.

## Datos de ejemplo

`datos/` trae 8 docentes, 7 materias, 16 cursos y un campus de 13 lugares con 19 caminos,
para que todas las pantallas tengan algo que mostrar. Las distancias del campus son aproximadas
y se pueden editar en `campus.txt` o desde *Búsquedas y Ordenamientos → Grafos y Dijkstra*.
