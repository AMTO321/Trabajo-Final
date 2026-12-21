#ifndef TEXTO_H
#define TEXTO_H

#include <string>
#include <vector>

enum class Alineacion { IZQUIERDA, DERECHA, CENTRO };

// Utilidades para acomodar texto en columnas.
//
// En UTF-8 una letra con tilde ocupa 2 bytes y un caracter de recuadro (como ─) ocupa 3,
// pero en pantalla todos ocupan UNA columna. Ademas los colores ANSI no ocupan espacio.
// Por eso aqui se mide el ancho VISIBLE y no el tamano en bytes (std::string::size).
class Texto {
public:
    static size_t ancho(const std::string& texto);
    static std::string sinColores(const std::string& texto);

    // Rellena con espacios hasta 'columnas'; si no cabe lo recorta y termina en "…"
    static std::string ajustar(const std::string& texto, size_t columnas,
                               Alineacion alineacion = Alineacion::IZQUIERDA);
    static std::string recortar(const std::string& texto, size_t columnas);
    static std::string repetir(const std::string& pieza, size_t veces);
    // Mayusculas que respetan tildes y enie: "árbol n-ario" -> "ÁRBOL N-ARIO". Quita espacios de los extremos.
    static std::string titulo(const std::string& texto);

    // Divide un parrafo en lineas de como maximo 'columnas' sin cortar palabras
    static std::vector<std::string> envolver(const std::string& texto, size_t columnas);

    static std::string numeroConMiles(long long n);   // 1234567 -> "1.234.567"
    static std::string numeroGrande(unsigned long long n);     // igual, para valores de 64 bits sin signo
    static std::string decimal(double valor, int decimales);
};

#endif
