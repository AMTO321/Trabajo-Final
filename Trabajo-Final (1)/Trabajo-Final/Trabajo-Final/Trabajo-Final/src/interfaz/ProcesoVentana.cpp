#include "ProcesoVentana.h"
#include <algorithm>
#include <csignal>
#include <cstdlib>
#include <fcntl.h>
#include <poll.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <unistd.h>

namespace {

pid_t procesoVentana = -1;

double escalaPara(double w, double h) {
    return std::min({1.0, w / ProcesoVentana::ANCHO_NORMAL, h / ProcesoVentana::ALTO_NORMAL});
}

void cerrarAnterior() {
    if (procesoVentana <= 0) return;
    // waitpid devuelve 0 solo si el hijo sigue vivo: asi nunca se envia la senal a otro proceso
    if (waitpid(procesoVentana, nullptr, WNOHANG) == 0) {
        kill(procesoVentana, SIGKILL);
        waitpid(procesoVentana, nullptr, 0);
    }
    procesoVentana = -1;
}

// Bucle de la ventana. Solo se redibuja cuando algo cambia (eventos o tamanio).
void ejecutar(const std::string& titulo, ContenidoVentana& contenido, int avisoListo) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return;
    SDL_Window* ventana = SDL_CreateWindow(titulo.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                           static_cast<int>(ProcesoVentana::ANCHO_NORMAL),
                                           static_cast<int>(ProcesoVentana::ALTO_NORMAL),
                                           SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (!ventana) return;
    SDL_SetWindowMinimumSize(ventana, 760, 480);
    SDL_Renderer* pintor = SDL_CreateRenderer(ventana, -1, 0);
    if (!pintor) return;
    SDL_RaiseWindow(ventana);
    const char listo = 1;
    if (write(avisoListo, &listo, 1) != 1) return;
    close(avisoListo);

    SDL_Texture* textura = nullptr;
    int tw = 0, th = 0;
    bool abierta = true, cambio = true;
    while (abierta) {
        int w = 0, h = 0;
        SDL_GetWindowSize(ventana, &w, &h);
        const double escala = escalaPara(w, h);

        SDL_Event e;
        bool hay = SDL_WaitEventTimeout(&e, 100) != 0;
        while (hay) {
            int mx = 0, my = 0;
            SDL_GetMouseState(&mx, &my);
            if (e.type == SDL_QUIT) abierta = false;
            else if (e.type == SDL_KEYDOWN && (e.key.keysym.sym == SDLK_ESCAPE || e.key.keysym.sym == SDLK_q)) abierta = false;
            else if (e.type == SDL_WINDOWEVENT) cambio = true;
            else if (contenido.evento(e, mx / escala, my / escala)) cambio = true;
            hay = SDL_PollEvent(&e) != 0;
        }
        if (!cambio || !abierta) continue;
        cambio = false;

        int rw = 0, rh = 0;
        SDL_GetRendererOutputSize(pintor, &rw, &rh);
        if (rw <= 0 || rh <= 0) continue;
        if (!textura || rw != tw || rh != th) {
            if (textura) SDL_DestroyTexture(textura);
            textura = SDL_CreateTexture(pintor, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, rw, rh);
            tw = rw;
            th = rh;
            if (!textura) break;
        }
        void* pixeles = nullptr;
        int paso = 0;
        if (SDL_LockTexture(textura, nullptr, &pixeles, &paso) != 0) break;
        cairo_surface_t* hoja = cairo_image_surface_create_for_data(static_cast<unsigned char*>(pixeles),
                                                                    CAIRO_FORMAT_RGB24, rw, rh, paso);
        cairo_t* c = cairo_create(hoja);
        cairo_scale(c, rw * escala / w, rh * escala / h);     // pantallas HiDPI y ventanas pequenas
        contenido.dibujar(c, w / escala, h / escala);
        cairo_destroy(c);
        cairo_surface_destroy(hoja);
        SDL_UnlockTexture(textura);
        SDL_RenderCopy(pintor, textura, nullptr, nullptr);
        SDL_RenderPresent(pintor);
    }
    SDL_Quit();
}

}

bool ProcesoVentana::abrir(const std::string& titulo, std::function<std::unique_ptr<ContenidoVentana>()> crear) {
    if (!std::getenv("DISPLAY") && !std::getenv("WAYLAND_DISPLAY")) return false;
    cerrarAnterior();

    int tubo[2];
    if (pipe(tubo) != 0) return false;
    const pid_t padre = getpid();
    const pid_t hijo = fork();
    if (hijo < 0) {
        close(tubo[0]);
        close(tubo[1]);
        return false;
    }

    if (hijo == 0) {
        close(tubo[0]);
        prctl(PR_SET_PDEATHSIG, SIGKILL);         // si el programa termina, la ventana se cierra
        if (getppid() != padre) _exit(1);
        const int nulo = open("/dev/null", O_RDWR);   // no ensuciar ni leer la consola del menu
        if (nulo >= 0) { dup2(nulo, 0); dup2(nulo, 1); dup2(nulo, 2); }
        std::unique_ptr<ContenidoVentana> contenido = crear();
        if (contenido) ejecutar(titulo, *contenido, tubo[1]);
        _exit(0);                                 // sin destructores globales: los datos son del padre
    }

    close(tubo[1]);
    procesoVentana = hijo;
    // El hijo avisa por el tubo cuando la ventana esta lista; si muere antes, el tubo se cierra
    pollfd espera{tubo[0], POLLIN, 0};
    char listo = 0;
    const int ESPERA_MAXIMA_MS = 8000;
    const bool ok = poll(&espera, 1, ESPERA_MAXIMA_MS) > 0 && read(tubo[0], &listo, 1) == 1;
    close(tubo[0]);
    if (!ok) cerrarAnterior();
    return ok;
}

bool ProcesoVentana::guardarImagen(ContenidoVentana& contenido, const std::string& archivo, int ancho, int alto) {
    cairo_surface_t* hoja = cairo_image_surface_create(CAIRO_FORMAT_RGB24, ancho, alto);
    cairo_t* c = cairo_create(hoja);
    const double escala = escalaPara(ancho, alto);
    cairo_scale(c, escala, escala);
    contenido.dibujar(c, ancho / escala, alto / escala);
    cairo_destroy(c);
    const bool ok = cairo_surface_write_to_png(hoja, archivo.c_str()) == CAIRO_STATUS_SUCCESS;
    cairo_surface_destroy(hoja);
    return ok;
}
