#ifndef MENU_H
#define MENU_H

#include <string>
#include <vector>
#include <functional>

// Menu de consola dibujado como un panel.
//
// Cada opcion recibe un numero en el orden en que se agrega (1, 2, 3...). La opcion de
// salida siempre es el 0. Las secciones solo agrupan opciones con un subtitulo.
//
// Dos formas de usarlo:
//   1) Con acciones:  menu.agregar("Texto", "detalle", [this] { hacerAlgo(); });
//                     menu.ejecutar();    // repite hasta elegir 0, con pausa tras cada accion
//   2) Con ids:       menu.agregar(ID, "Texto");  int id = menu.mostrar();
class Menu {
public:
    using Accion = std::function<void()>;

private:
    struct Elemento {
        int id;
        std::string texto;
        std::string detalle;
        Accion accion;
        bool esSeccion;
        bool pausar;       // false para opciones que abren otro menu
    };

    std::string titulo;
    std::string descripcion;
    std::vector<Elemento> elementos;
    int idSalida;
    std::string textoSalida;
    Accion portada;            // se dibuja antes del panel (por ejemplo, el panel de inicio)
    int siguienteId;

    std::vector<const Elemento*> opciones() const;
    void dibujar() const;

public:
    explicit Menu(const std::string& titulo, const std::string& descripcion = "");

    Menu& seccion(const std::string& nombre);
    Menu& agregar(int id, const std::string& texto, const std::string& detalle = "");
    Menu& agregar(const std::string& texto, const std::string& detalle, Accion accion);
    Menu& submenu(const std::string& texto, const std::string& detalle, Accion abrir);
    Menu& salida(const std::string& texto, int id = -1);
    Menu& conPortada(Accion dibujarPortada);

    int mostrar() const;   // dibuja, lee la opcion y devuelve su id
    void ejecutar();       // bucle completo con acciones (opcion 0 = salir)
    int getIdSalida() const { return idSalida; }
};

#endif
