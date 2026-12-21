#include "Dibujo.h"
#include <pango/pangocairo.h>
#include <cmath>

namespace {

PangoLayout* crearCapa(cairo_t* c, const std::string& s, double tamanio, bool negrita) {
    PangoLayout* capa = pango_cairo_create_layout(c);
    PangoFontDescription* fuente = pango_font_description_from_string("Noto Sans, DejaVu Sans, Sans");
    pango_font_description_set_absolute_size(fuente, tamanio * PANGO_SCALE);
    pango_font_description_set_weight(fuente, negrita ? PANGO_WEIGHT_BOLD : PANGO_WEIGHT_NORMAL);
    pango_layout_set_font_description(capa, fuente);
    pango_font_description_free(fuente);
    pango_layout_set_text(capa, s.c_str(), -1);
    return capa;
}

double corrimiento(Dibujo::Lado lado, int ancho) {
    if (lado == Dibujo::Lado::CENTRO) return ancho / 2.0;
    if (lado == Dibujo::Lado::DERECHA) return ancho;
    return 0;
}

}

void Dibujo::usar(cairo_t* c, const Color& k, double alfa) { cairo_set_source_rgba(c, k.r, k.g, k.b, alfa); }

void Dibujo::rectangulo(cairo_t* c, double x, double y, double w, double h, double r) {
    const double PI = 3.14159265358979;
    cairo_new_sub_path(c);
    cairo_arc(c, x + w - r, y + r, r, -PI / 2, 0);
    cairo_arc(c, x + w - r, y + h - r, r, 0, PI / 2);
    cairo_arc(c, x + r, y + h - r, r, PI / 2, PI);
    cairo_arc(c, x + r, y + r, r, PI, 3 * PI / 2);
    cairo_close_path(c);
}

double Dibujo::texto(cairo_t* c, double x, double y, const std::string& s, double tamanio, bool negrita,
                     const Color& k, Lado lado, double ancho) {
    PangoLayout* capa = crearCapa(c, s, tamanio, negrita);
    if (ancho > 0) {
        pango_layout_set_width(capa, static_cast<int>(ancho * PANGO_SCALE));
        pango_layout_set_ellipsize(capa, PANGO_ELLIPSIZE_END);
    }
    int w = 0, h = 0;
    pango_layout_get_pixel_size(capa, &w, &h);
    usar(c, k);
    cairo_move_to(c, x - corrimiento(lado, w), y - h / 2.0);
    pango_cairo_show_layout(c, capa);
    cairo_new_path(c);      // si no, el siguiente trazo empezaria unido a este texto
    g_object_unref(capa);
    return w;
}

double Dibujo::medir(cairo_t* c, const std::string& s, double tamanio, bool negrita) {
    PangoLayout* capa = crearCapa(c, s, tamanio, negrita);
    int w = 0, h = 0;
    pango_layout_get_pixel_size(capa, &w, &h);
    g_object_unref(capa);
    return w;
}

void Dibujo::textoConContorno(cairo_t* c, double x, double y, const std::string& s, double tamanio, bool negrita,
                              const Color& k, const Color& contorno) {
    PangoLayout* capa = crearCapa(c, s, tamanio, negrita);
    int w = 0, h = 0;
    pango_layout_get_pixel_size(capa, &w, &h);
    cairo_move_to(c, x - w / 2.0, y - h / 2.0);
    pango_cairo_layout_path(c, capa);
    usar(c, contorno);
    cairo_set_line_width(c, 6);
    cairo_set_line_join(c, CAIRO_LINE_JOIN_ROUND);
    cairo_stroke(c);
    usar(c, k);
    cairo_move_to(c, x - w / 2.0, y - h / 2.0);
    pango_cairo_show_layout(c, capa);
    cairo_new_path(c);
    g_object_unref(capa);
}
