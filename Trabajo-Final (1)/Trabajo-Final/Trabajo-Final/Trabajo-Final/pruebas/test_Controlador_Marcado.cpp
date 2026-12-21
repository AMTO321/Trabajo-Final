#include "mini_test.h"
#include "fixture.h"

// Una prueba por funcion publica del Controlador (profesor, pruebas de hora y menus).
// Datos base (datosBasicos): profesor 1 = 0605293885 con NRC 10001 (Lun 07-09) y 10002 (Lun 09-11);
//                            profesor 2 = 1710034065 con NRC 10003 (Mar 07-09).

static const std::string P1 = "0605293885\n";   // cedula del profesor 1

// Marca un ingreso/salida simulando teclado y reloj. Devuelve lo que se imprimio.
static std::string ingreso(Controlador& c, const std::string& fecha, int h, int m, const std::string& teclas) {
    RelojFijo reloj(fecha, h, m);
    Consola k(teclas);
    c.loginProfesor();
    return k.texto();
}
static std::string salida(Controlador& c, const std::string& fecha, int h, int m, const std::string& teclas) {
    RelojFijo reloj(fecha, h, m);
    Consola k(teclas);
    c.logoutProfesor();
    return k.texto();
}

// =====================================================================
//  loginProfesor (registro de ingreso con la hora actual)
// =====================================================================
TEST(Controlador_loginProfesor) {
    ArchivosTemporales tmp;
    {   // puntual: registra y guarda
        datosBasicos();
        Controlador c = crear();
        std::string s = ingreso(c, LUNES_FECHA, 7, 5, P1 + "1\n");
        CHECK_EQ(c.getRegistros().getTamanio(), 1u);
        const RegistroAsistencia& r = c.getRegistros().getCabeza()->getDato();
        CHECK_EQ(r.getFecha(), "2026-11-02");
        CHECK_EQ(r.getHora(), "07:05");
        CHECK_EQ(r.getNrc(), "10001");
        CHECK_EQ(r.getCedula(), "0605293885");
        CHECK_EQ(r.getTipo(), "ENTRADA");
        CHECK_EQ(r.getEstado(), "PUNTUAL");
        CHECK_EQ(ArchivosTemporales::leer("asistencias.txt"), "2026-11-02,07:05,0605293885,10001,ENTRADA,PUNTUAL\n");
        CHECK_CONTAINS(s, "Entrada registrada a las 07:05. Estado: PUNTUAL.");
        CHECK_CONTAINS(s, "[SIMULADO] 2026-11-02 07:05 (LUNES)");   // muestra el reloj al inicio
    }
    {   // limite entre puntual (07:10) y atraso (07:11)
        ArchivosTemporales::borrar(); datosBasicos();
        Controlador c = crear();
        ingreso(c, LUNES_FECHA, 7, 0, P1 + "1\n");
        CHECK_EQ(c.getRegistros().getCola()->getDato().getEstado(), "PUNTUAL");

        ArchivosTemporales::borrar(); datosBasicos();
        Controlador d = crear();
        ingreso(d, LUNES_FECHA, 7, 10, P1 + "1\n");
        CHECK_EQ(d.getRegistros().getCola()->getDato().getEstado(), "PUNTUAL");

        ArchivosTemporales::borrar(); datosBasicos();
        Controlador e = crear();
        std::string s = ingreso(e, LUNES_FECHA, 7, 11, P1 + "1\n");
        CHECK_EQ(e.getRegistros().getCola()->getDato().getEstado(), "ATRASO");
        CHECK_CONTAINS(s, "con ATRASO");
    }
    {   // antes de la hora: rechaza
        ArchivosTemporales::borrar(); datosBasicos();
        Controlador c = crear();
        std::string s = ingreso(c, LUNES_FECHA, 6, 59, P1 + "1\n");
        CHECK(c.getRegistros().estaVacia());
        CHECK_CONTAINS(s, "Aún no es hora. La clase inicia a las 07:00");
    }
    {   // ultimo minuto permitido (08:59) y plazo vencido (09:00)
        ArchivosTemporales::borrar(); datosBasicos();
        Controlador c = crear();
        std::string tarde = ingreso(c, LUNES_FECHA, 9, 0, P1 + "1\n");
        CHECK(c.getRegistros().estaVacia());
        CHECK_CONTAINS(tarde, "El plazo para registrar la entrada terminó a las 08:59");
        ingreso(c, LUNES_FECHA, 8, 59, P1 + "1\n");
        CHECK_EQ(c.getRegistros().getTamanio(), 1u);
        CHECK_EQ(c.getRegistros().getCabeza()->getDato().getEstado(), "ATRASO");
    }
    {   // duplicado el mismo dia: rechaza
        ArchivosTemporales::borrar(); datosBasicos();
        Controlador c = crear();
        ingreso(c, LUNES_FECHA, 7, 5, P1 + "1\n");
        std::string s = ingreso(c, LUNES_FECHA, 7, 6, P1 + "1\n");
        CHECK_EQ(c.getRegistros().getTamanio(), 1u);
        CHECK_CONTAINS(s, "Ya registró su entrada hoy en el NRC 10001 a las 07:05");
    }
    {   // otro curso del mismo profesor es independiente; uno de otro horario aun no es hora
        ArchivosTemporales::borrar(); datosBasicos();
        Controlador c = crear();
        ingreso(c, LUNES_FECHA, 7, 5, P1 + "1\n");
        std::string s = ingreso(c, LUNES_FECHA, 7, 5, P1 + "2\n");   // NRC 10002 empieza a las 09:00
        CHECK_CONTAINS(s, "Aún no es hora. La clase inicia a las 09:00");
        CHECK_EQ(c.getRegistros().getTamanio(), 1u);
        ingreso(c, LUNES_FECHA, 9, 3, P1 + "2\n");
        CHECK_EQ(c.getRegistros().getTamanio(), 2u);
        CHECK_EQ(c.getRegistros().getCola()->getDato().getNrc(), "10002");
    }
    {   // dia incorrecto y fin de semana
        ArchivosTemporales::borrar(); datosBasicos();
        Controlador c = crear();
        CHECK_CONTAINS(ingreso(c, MARTES_FECHA, 7, 5, P1 + "1\n"), "se dicta los Lunes y hoy es Martes");
        CHECK_CONTAINS(ingreso(c, SABADO_FECHA, 7, 5, P1 + "1\n"), "fin de semana");
        CHECK(c.getRegistros().estaVacia());
    }
    {   // otro profesor: solo ve sus cursos
        ArchivosTemporales::borrar(); datosBasicos();
        Controlador c = crear();
        std::string s = ingreso(c, MARTES_FECHA, 7, 5, "1710034065\n1\n");
        CHECK_EQ(c.getRegistros().getTamanio(), 1u);
        CHECK_EQ(c.getRegistros().getCabeza()->getDato().getNrc(), "10003");
        CHECK_NOT_CONTAINS(s, "10001");
        CHECK_NOT_CONTAINS(s, "10002");
    }
    {   // dos profesores no pueden registrar ingreso a la misma hora el mismo dia
        ArchivosTemporales::borrar(); datosBasicos();
        ArchivosTemporales::escribir("asistencias.txt", "2026-11-02,07:05,1710034065,10003,ENTRADA,PUNTUAL\n");
        Controlador c = crear();
        std::string s = ingreso(c, LUNES_FECHA, 7, 10, P1 + "1\n");
        CHECK(c.getRegistros().getTamanio() == 1u);
        CHECK_CONTAINS(s, "El profesor Almeida Ana ya registró su entrada hoy a las 07:05 (NRC 10003)");
        CHECK_CONTAINS(s, "Dos profesores no pueden coincidir el mismo día a la misma hora");
    }
    {   // identificacion: cedula invalida, no registrada o cancelada
        ArchivosTemporales::borrar(); datosBasicos();
        Controlador c = crear();
        CHECK_CONTAINS(ingreso(c, LUNES_FECHA, 7, 5, "123\n"), "La cédula ingresada no es válida");
        CHECK_CONTAINS(ingreso(c, LUNES_FECHA, 7, 5, "1701234567\n"), "No hay ningún docente registrado con esa cédula");
        ingreso(c, LUNES_FECHA, 7, 5, "0\n");
        ingreso(c, LUNES_FECHA, 7, 5, P1 + "0\n");       // cancela en la seleccion de curso
        CHECK(c.getRegistros().estaVacia());
    }
    {   // profesor sin cursos
        ArchivosTemporales::borrar(); datosBasicos();
        ArchivosTemporales::escribir("profesores.txt",
            "0605293885,Adrian Michael,Toa Orejuela\n1710034065,Ana,Almeida\n3000000012,Luis,Mora\n");
        Controlador c = crear();
        std::string s = ingreso(c, LUNES_FECHA, 7, 5, "3000000012\n");
        CHECK_CONTAINS(s, "No tiene cursos asignados.");
        CHECK(c.getRegistros().estaVacia());
    }
    {   // persiste entre ejecuciones y sigue sin dejar duplicar
        ArchivosTemporales::borrar(); datosBasicos();
        { Controlador c = crear(); ingreso(c, LUNES_FECHA, 7, 5, P1 + "1\n"); }
        Controlador otra = crear();
        CHECK_EQ(otra.getRegistros().getTamanio(), 1u);
        CHECK_CONTAINS(ingreso(otra, LUNES_FECHA, 7, 20, P1 + "1\n"), "Ya registró su entrada");
    }
}

// =====================================================================
//  logoutProfesor (registro de salida con la hora actual)
// =====================================================================
TEST(Controlador_logoutProfesor) {
    ArchivosTemporales tmp;
    {   // sin ingreso previo: rechaza
        datosBasicos();
        Controlador c = crear();
        std::string s = salida(c, LUNES_FECHA, 8, 55, P1 + "1\n");
        CHECK(c.getRegistros().estaVacia());
        CHECK_CONTAINS(s, "Primero debe registrar su entrada en el NRC 10001 hoy");
    }
    {   // ok: guarda el registro
        ArchivosTemporales::borrar(); datosBasicos();
        Controlador c = crear();
        ingreso(c, LUNES_FECHA, 7, 5, P1 + "1\n");
        std::string s = salida(c, LUNES_FECHA, 8, 55, P1 + "1\n");
        CHECK_EQ(c.getRegistros().getTamanio(), 2u);
        const RegistroAsistencia& r = c.getRegistros().getCola()->getDato();
        CHECK_EQ(r.getTipo(), "SALIDA");
        CHECK_EQ(r.getEstado(), "REGISTRADA");
        CHECK_EQ(r.getHora(), "08:55");
        CHECK_CONTAINS(s, "Salida registrada a las 08:55 para el NRC 10001");
        CHECK_CONTAINS(ArchivosTemporales::leer("asistencias.txt"), "2026-11-02,08:55,0605293885,10001,SALIDA,REGISTRADA");
    }
    {   // solo en los ultimos 10 minutos: 08:49 y 09:00 rechazan, 08:50 y 08:59 aceptan
        ArchivosTemporales::borrar(); datosBasicos();
        Controlador c = crear();
        ingreso(c, LUNES_FECHA, 7, 5, P1 + "1\n");
        CHECK_CONTAINS(salida(c, LUNES_FECHA, 8, 49, P1 + "1\n"), "La salida se registra entre las 08:50 y las 08:59");
        CHECK_CONTAINS(salida(c, LUNES_FECHA, 9, 0, P1 + "1\n"), "La salida se registra entre las 08:50 y las 08:59");
        CHECK_EQ(c.getRegistros().getTamanio(), 1u);
        salida(c, LUNES_FECHA, 8, 50, P1 + "1\n");
        CHECK_EQ(c.getRegistros().getTamanio(), 2u);

        ArchivosTemporales::borrar(); datosBasicos();
        Controlador d = crear();
        ingreso(d, LUNES_FECHA, 7, 5, P1 + "1\n");
        salida(d, LUNES_FECHA, 8, 59, P1 + "1\n");
        CHECK_EQ(d.getRegistros().getTamanio(), 2u);
    }
    {   // salida duplicada: rechaza
        ArchivosTemporales::borrar(); datosBasicos();
        Controlador c = crear();
        ingreso(c, LUNES_FECHA, 7, 5, P1 + "1\n");
        salida(c, LUNES_FECHA, 8, 55, P1 + "1\n");
        std::string s = salida(c, LUNES_FECHA, 8, 56, P1 + "1\n");
        CHECK_EQ(c.getRegistros().getTamanio(), 2u);
        CHECK_CONTAINS(s, "Ya registró su salida hoy en el NRC 10001");
    }
    {   // dia incorrecto y fin de semana
        ArchivosTemporales::borrar(); datosBasicos();
        Controlador c = crear();
        CHECK_CONTAINS(salida(c, MARTES_FECHA, 8, 55, P1 + "1\n"), "se dicta los Lunes");
        CHECK_CONTAINS(salida(c, SABADO_FECHA, 8, 55, P1 + "1\n"), "fin de semana");
    }
    {   // el ingreso de un dia no vale para otro
        ArchivosTemporales::borrar(); datosBasicos();
        Controlador c = crear();
        ingreso(c, LUNES_FECHA, 7, 5, P1 + "1\n");
        CHECK_CONTAINS(salida(c, "2026-11-09", 8, 55, P1 + "1\n"), "Primero debe registrar su entrada");
    }
}

// =====================================================================
//  verMisCursos
// =====================================================================
TEST(Controlador_verMisCursos) {
    ArchivosTemporales tmp;
    {   // lista solo sus cursos
        datosBasicos();
        Controlador c = crear();
        Consola k(P1);
        c.verMisCursos();
        std::string s = k.texto();
        CHECK_CONTAINS(s, "Lunes | 07:00 - 09:00 | 10001 | Algebra Lineal");
        CHECK_CONTAINS(s, "Lunes | 09:00 - 11:00 | 10002 | Ecuaciones Diferenciales");
        CHECK_NOT_CONTAINS(s, "10003");
        CHECK_NOT_CONTAINS(s, "periodo");
    }
    {   // ordenados por dia y hora
        ArchivosTemporales::borrar(); datosBasicos();
        ArchivosTemporales::escribir("cursos.txt",
            "10001,ALGE101,0605293885,VIERNES,420,540\n"
            "10002,EDIF201,0605293885,LUNES,660,780\n"
            "10004,CALC101,0605293885,LUNES,420,540\n");
        Controlador c = crear();
        Consola k(P1);
        c.verMisCursos();
        std::string s = k.texto();
        CHECK(s.find("10004") < s.find("10002"));      // Lunes 07:00 antes que Lunes 11:00
        CHECK(s.find("10002") < s.find("10001"));      // Lunes antes que Viernes
    }
    {   // sin cursos, cancelado o cedula no registrada
        ArchivosTemporales::borrar(); datosBasicos();
        ArchivosTemporales::escribir("profesores.txt",
            "0605293885,Adrian Michael,Toa Orejuela\n1710034065,Ana,Almeida\n3000000012,Luis,Mora\n");
        Controlador c = crear();
        { Consola k("3000000012\n"); c.verMisCursos(); CHECK_CONTAINS(k.texto(), "No tiene cursos asignados."); }
        { Consola k("0\n"); c.verMisCursos(); CHECK_NOT_CONTAINS(k.texto(), "NRC"); }
        { Consola k("1701234567\n"); c.verMisCursos(); CHECK_CONTAINS(k.texto(), "No hay ningún docente registrado"); }
        { Consola k("123\n"); c.verMisCursos(); CHECK_CONTAINS(k.texto(), "La cédula ingresada no es válida"); }
    }
}

// =====================================================================
//  pruebaLogin / pruebaLogout
//  Curso 10001 (prof 1): Lunes 07:00-09:00 -> a tiempo 07:00-07:10, con atraso 07:11-08:59,
//                        deslogin (salida) 08:50-08:59.
//  Teclas despues de cedula y curso: hora ficticia; luego el submenu (1 otro curso, 2 repetir, 0 volver).
//  Es una prueba: no guarda nada.
// =====================================================================
static std::string correrPruebaLogin(const std::string& teclas) {
    Consola k(P1 + "1\n" + teclas);
    Controlador c = crear();
    c.pruebaLogin();
    return k.texto();
}
static std::string correrPruebaLogout(const std::string& teclas) {
    Consola k(P1 + "1\n" + teclas);
    Controlador c = crear();
    c.pruebaLogout();
    return k.texto();
}

TEST(Controlador_pruebaLogin) {
    ArchivosTemporales tmp;
    datosBasicos();
    {   // ingreso a tiempo, hora escrita por teclado
        std::string s = correrPruebaLogin("7:05\n0\n");
        CHECK_CONTAINS(s, "ENSAYO DE ENTRADA");
        CHECK_CONTAINS(s, "Entrada a tiempo: 07:00 a 07:10");
        CHECK_CONTAINS(s, "Entrada con atraso: 07:11 a 08:59");
        CHECK_CONTAINS(s, "Hora de entrada (ej.");
        CHECK_CONTAINS(s, "07:05  Entrada a tiempo.");
        CHECK_CONTAINS(s, "Entrada 07:05 → a tiempo");
    }
    {   // acepta las 7 am y varios formatos de hora
        CHECK_CONTAINS(correrPruebaLogin("7\n0\n"), "07:00  Entrada a tiempo");
        CHECK_CONTAINS(correrPruebaLogin("07:00\n0\n"), "07:00  Entrada a tiempo");
        CHECK_CONTAINS(correrPruebaLogin("7am\n0\n"), "07:00  Entrada a tiempo");
        CHECK_CONTAINS(correrPruebaLogin("7:05 AM\n0\n"), "07:05  Entrada a tiempo");
    }
    {   // limite de los primeros 10 minutos: 07:10 a tiempo, 07:11 con atraso
        CHECK_CONTAINS(correrPruebaLogin("7:10\n0\n"), "07:10  Entrada a tiempo");
        std::string s = correrPruebaLogin("7:11\n0\n");
        CHECK_CONTAINS(s, "07:11  Entrada con atraso.");
        CHECK_CONTAINS(s, "Entrada 07:11 → con atraso");
        CHECK_NOT_CONTAINS(s, "Entrada a tiempo.");
    }
    {   // ingreso fuera del plazo: pide otra hora
        std::string s = correrPruebaLogin("9:00\n10am\n8:50\n0\n");
        CHECK_CONTAINS(s, "09:00  El plazo para registrar la entrada terminó a las 08:59. Quedaría como ausente.");
        CHECK_CONTAINS(s, "10:00  El plazo para registrar la entrada terminó");
        CHECK_CONTAINS(s, "Intente con otra hora de entrada.");
        CHECK_CONTAINS(s, "08:50  Entrada con atraso.");
    }
    {   // solo se permiten horas entre 07:00 y 21:00
        std::string s = correrPruebaLogin("21:01\n9:30pm\n22:00\n06:59\n5am\n0\n");
        CHECK_CONTAINS(s, "El horario de clases va de 07:00 a 21:00");
        CHECK_NOT_CONTAINS(s, "Entrada a tiempo.");
        CHECK_NOT_CONTAINS(s, "Entrada con atraso.");
        std::string t = correrPruebaLogin("9pm\n0\n");                 // 21:00 si es ingresable
        CHECK_NOT_CONTAINS(t, "El horario de clases va de");
        CHECK_CONTAINS(t, "21:00  El plazo para registrar la entrada terminó");
    }
    {   // hora con formato invalido: repite
        std::string s = correrPruebaLogin("abc\n25:00\n7:5\n\n0\n");
        CHECK_CONTAINS(s, "Hora inválida");
        CHECK_NOT_CONTAINS(s, "Entrada a tiempo.");
    }
    {   // repetir la prueba con este curso (opcion 2)
        std::string s = correrPruebaLogin("7:05\n2\n7:30\n0\n");
        CHECK_CONTAINS(s, "Entrada 07:05 → a tiempo");
        CHECK_CONTAINS(s, "Entrada 07:30 → con atraso");
    }
    {   // probar con otro curso (opcion 1)
        std::string s = correrPruebaLogin("7:05\n1\n2\n9:05\n0\n");
        CHECK_CONTAINS(s, "NRC 10002 · Ecuaciones Diferenciales");
        CHECK_CONTAINS(s, "Entrada a tiempo: 09:00 a 09:10");
        CHECK_CONTAINS(s, "09:05  Entrada a tiempo");
    }
    {   // antes de la hora de inicio del otro curso: aun no es hora
        std::string s = correrPruebaLogin("7:05\n1\n2\n8:00\n0\n");
        CHECK_CONTAINS(s, "08:00  Aún no es hora. La clase inicia a las 09:00.");
    }
    {   // opcion 2 pero cancelando la eleccion del curso: sigue con el mismo
        std::string s = correrPruebaLogin("7:05\n1\n0\n0\n");
        CHECK_CONTAINS(s, "Hora de entrada (ej.");
    }
    {   // submenu fuera de rango: repite
        CHECK_CONTAINS(correrPruebaLogin("7:05\n5\n0\n"), "El valor debe estar entre 0 y 2");
    }
    {   // no guarda nada
        Controlador c = crear();
        Consola k(P1 + "1\n7:05\n0\n");
        c.pruebaLogin();
        CHECK(c.getRegistros().estaVacia());
        CHECK_FALSE(ArchivosTemporales::existe("asistencias.txt"));
    }
    {   // cancelar / identificacion
        Controlador c = crear();
        { Consola k("0\n"); c.pruebaLogin(); }                                   // cedula
        { Consola k(P1 + "0\n"); c.pruebaLogin(); }                              // curso
        { Consola k(P1 + "1\n0\n"); c.pruebaLogin(); }                           // hora
        { Consola k("1701234567\n"); c.pruebaLogin(); CHECK_CONTAINS(k.texto(), "No hay ningún docente registrado"); }
        { Consola k("123\n"); c.pruebaLogin(); CHECK_CONTAINS(k.texto(), "La cédula ingresada no es válida"); }
    }
}

TEST(Controlador_pruebaLogout) {
    ArchivosTemporales tmp;
    datosBasicos();
    {   // salida a tiempo, hora escrita por teclado
        std::string s = correrPruebaLogout("8:55\n0\n");
        CHECK_CONTAINS(s, "ENSAYO DE SALIDA");
        CHECK_CONTAINS(s, "Salida a tiempo: 08:50 a 08:59");
        CHECK_CONTAINS(s, "Hora de salida (ej.");
        CHECK_CONTAINS(s, "08:55  Salida a tiempo.");
        CHECK_CONTAINS(s, "Salida 08:55 → a tiempo");
    }
    {   // solo los ultimos 10 minutos: 08:49 y 09:00 rechazan; 08:50 y 08:59 aceptan
        std::string s = correrPruebaLogout("8:49\n9am\n8:50\n0\n");
        CHECK_CONTAINS(s, "08:49  La salida se registra entre las 08:50 y las 08:59.");
        CHECK_CONTAINS(s, "09:00  La salida se registra entre las 08:50 y las 08:59.");
        CHECK_CONTAINS(s, "Intente con otra hora de salida.");
        CHECK_CONTAINS(s, "08:50  Salida a tiempo");
        CHECK_CONTAINS(correrPruebaLogout("8:59\n0\n"), "08:59  Salida a tiempo");
        CHECK_CONTAINS(correrPruebaLogout("7:05\n0\n"), "07:05  La salida se registra entre las 08:50 y las 08:59.");
    }
    {   // solo se permiten horas entre 07:00 y 21:00
        std::string s = correrPruebaLogout("21:01\n9:30pm\n06:59\n0\n");
        CHECK_CONTAINS(s, "El horario de clases va de 07:00 a 21:00");
        CHECK_NOT_CONTAINS(s, "Salida a tiempo.");
    }
    {   // hora con formato invalido: repite
        std::string s = correrPruebaLogout("abc\n8:5\n0\n");
        CHECK_CONTAINS(s, "Hora inválida");
        CHECK_NOT_CONTAINS(s, "Salida a tiempo.");
    }
    {   // probar con otro curso (opcion 1) y repetir (opcion 2)
        std::string s = correrPruebaLogout("8:55\n1\n2\n10:55\n2\n10:50\n0\n");
        CHECK_CONTAINS(s, "Salida a tiempo: 10:50 a 10:59");
        CHECK_CONTAINS(s, "10:55  Salida a tiempo");
        CHECK_CONTAINS(s, "10:50  Salida a tiempo");
    }
    {   // no guarda nada
        Controlador c = crear();
        Consola k(P1 + "1\n8:55\n0\n");
        c.pruebaLogout();
        CHECK(c.getRegistros().estaVacia());
        CHECK_FALSE(ArchivosTemporales::existe("asistencias.txt"));
    }
    {   // cancelar / identificacion
        Controlador c = crear();
        { Consola k("0\n"); c.pruebaLogout(); }
        { Consola k(P1 + "0\n"); c.pruebaLogout(); }
        { Consola k(P1 + "1\n0\n"); c.pruebaLogout(); }
        { Consola k("1701234567\n"); c.pruebaLogout(); CHECK_CONTAINS(k.texto(), "No hay ningún docente registrado"); }
    }
}

// =====================================================================
//  Menus: cada opcion tiene numero fijo (1, 2, 3...) y 0 siempre vuelve.
//  Las opciones de accion se ven como "[n]    Texto"; las que abren otro menu como "[n]  ▸ Texto".
// =====================================================================

// =====================================================================
//  menuHorasDePrueba   [1] entrada  [2] salida  [0] volver
// =====================================================================
TEST(Controlador_menuHorasDePrueba) {
    ArchivosTemporales tmp;
    datosBasicos();
    {   // opciones del menu
        Controlador c = crear();
        Consola k("0\n");
        c.menuHorasDePrueba();
        CHECK_CONTAINS(k.texto(), "ENSAYAR HORARIOS");
        CHECK_CONTAINS(k.texto(), "1. Ensayar hora de entrada");
        CHECK_CONTAINS(k.texto(), "2. Ensayar hora de salida");
        CHECK_CONTAINS(k.texto(), "0. Volver");
    }
    {   // opcion 1 abre el ensayo de entrada, opcion 2 el de salida
        Controlador c = crear();
        Consola k("1\n" + P1 + "1\n7:05\n0\n" + "2\n" + P1 + "1\n8:55\n0\n" + "0\n");
        c.menuHorasDePrueba();
        CHECK_CONTAINS(k.texto(), "ENSAYO DE ENTRADA");
        CHECK_CONTAINS(k.texto(), "07:05  Entrada a tiempo");
        CHECK_CONTAINS(k.texto(), "ENSAYO DE SALIDA");
        CHECK_CONTAINS(k.texto(), "08:55  Salida a tiempo");
        CHECK(c.getRegistros().estaVacia());
    }
    {   // opcion fuera de rango o no numerica: repite
        Controlador c = crear();
        Consola k("3\nabc\n0\n");
        c.menuHorasDePrueba();
        CHECK_CONTAINS(k.texto(), "El valor debe estar entre 0 y 2");
        CHECK_CONTAINS(k.texto(), "Ingrese un número entero entre 0 y 2");
    }
}

// =====================================================================
//  menuListados   [1] profesores  [2] materias  [3] cursos  [0] volver
// =====================================================================
TEST(Controlador_menuListados) {
    ArchivosTemporales tmp;
    datosBasicos();
    {   // opciones y cada listado
        Controlador c = crear();
        Consola k("1\n2\n3\n0\n");
        c.menuListados();
        std::string s = k.texto();
        CHECK_CONTAINS(s, "REPORTES");
        CHECK_CONTAINS(s, "1. Profesores");
        CHECK_CONTAINS(s, "2. Materias");
        CHECK_CONTAINS(s, "3. Cursos");
        CHECK_CONTAINS(s, "0. Volver");
        CHECK_NOT_CONTAINS(s, "Periodos");
        CHECK_CONTAINS(s, "PROFESORES (2)");
        CHECK_CONTAINS(s, "MATERIAS (3)");
        CHECK_CONTAINS(s, "CURSOS (3)");
    }
    {   // opcion fuera de rango: repite
        Controlador c = crear();
        Consola k("4\n0\n");
        c.menuListados();
        CHECK_CONTAINS(k.texto(), "El valor debe estar entre 0 y 3");
    }
}

// =====================================================================
//  menuAdmin   [1] inscribir  [2] retirar  [3] crear curso  [4] suprimir curso
//              [5] reportes   [6] pagos    [7] busquedas   [0] volver
// =====================================================================
TEST(Controlador_menuAdmin) {
    ArchivosTemporales tmp;
    {   // solo opciones, sin subtitulos ni lineas de iguales
        Controlador c = crear();
        Consola k("0\n");
        c.menuAdmin();
        std::string s = k.texto();
        CHECK_CONTAINS(s, "MENU DE ADMINISTRADOR");
        CHECK(s.find("DOCENTES") == std::string::npos);   // sin subtitulos
        CHECK_CONTAINS(s, "1. agregar profesor");
        CHECK_CONTAINS(s, "2. eliminar profesor");
        CHECK_CONTAINS(s, "3. Crear NRC");
        CHECK_CONTAINS(s, "4. Suprimir curso");
        CHECK_CONTAINS(s, "5. Reportes");
        CHECK_CONTAINS(s, "6. Calendario de pagos");
        CHECK_CONTAINS(s, "7. Estructura de datos del segundo parcial");
        CHECK_CONTAINS(s, "0. Volver al inicio");
        CHECK_NOT_CONTAINS(s, "8. ");
    }
    {   // opcion fuera de rango: repite
        ArchivosTemporales::borrar();
        Controlador c = crear();
        Consola k("8\nabc\n0\n");
        c.menuAdmin();
        CHECK_CONTAINS(k.texto(), "El valor debe estar entre 0 y 7");
    }
    {   // cada opcion llama a su funcion
        ArchivosTemporales::borrar();
        datosBasicos();
        Controlador c = crear();
        Consola k("1\n0\n" "2\n0\n" "3\n0\n" "4\n0\n" "5\n0\n" "6\n0\n" "7\n0\n" "0\n");
        c.menuAdmin();
        std::string s = k.texto();
        CHECK_CONTAINS(s, "INSCRIBIR PROFESOR");
        CHECK_CONTAINS(s, "RETIRAR PROFESOR");
        CHECK_CONTAINS(s, "CREAR CURSO");
        CHECK_CONTAINS(s, "SUPRIMIR CURSO");
        CHECK_CONTAINS(s, "REPORTES");
        CHECK_CONTAINS(s, "PAGOS");
        CHECK_CONTAINS(s, "ESTRUCTURA DE DATOS SEGUNDO PARCIAL");
    }
    {   // crear un curso desde el menu
        ArchivosTemporales::borrar();
        datosSinCursos();
        Controlador c = crear();
        Consola k("3\n4\n1\n10001\n1\n1\ns\n0\n");
        c.menuAdmin();
        CHECK_EQ(c.getCursos().getTamanio(), 1u);
        CHECK_CONTAINS(k.texto(), "Curso creado con NRC 10001");
    }
}

// =====================================================================
//  menuProfesor   [1] entrada  [2] salida  [3] mis clases  [4] recorrido
//                 [5] ensayar horarios  [0] volver
// =====================================================================
TEST(Controlador_menuProfesor) {
    ArchivosTemporales tmp;
    {   // opciones y navegacion: ver clases, registrar entrada (NRC 10001) y salir
        datosBasicos();
        Controlador c = crear();
        RelojFijo reloj(LUNES_FECHA, 7, 5);
        Consola k("3\n" + P1 + "1\n" + P1 + "1\n" + "0\n");
        c.menuProfesor();
        std::string s = k.texto();
        CHECK_CONTAINS(s, "PROFESOR");
        CHECK_CONTAINS(s, "1. Registrar entrada");
        CHECK_CONTAINS(s, "2. Registrar salida");
        CHECK_CONTAINS(s, "3. Mis clases");
        CHECK_CONTAINS(s, "4. Mi recorrido del día");
        CHECK_CONTAINS(s, "5. Ensayar horarios");
        CHECK_CONTAINS(s, "0. Volver al inicio");
        CHECK_CONTAINS(s, "Lunes | 07:00 - 09:00 | 10001");
        CHECK_EQ(c.getRegistros().getTamanio(), 1u);
    }
    {   // la opcion 2 llama a la salida
        ArchivosTemporales::borrar(); datosBasicos();
        Controlador c = crear();
        RelojFijo reloj(LUNES_FECHA, 8, 55);
        Consola k("2\n" + P1 + "1\n0\n");
        c.menuProfesor();
        CHECK_CONTAINS(k.texto(), "Primero debe registrar su entrada");
    }
    {   // la opcion 5 abre el ensayo de horarios y no registra nada real
        ArchivosTemporales::borrar(); datosBasicos();
        Controlador c = crear();
        Consola k("5\n1\n" + P1 + "1\n7:05\n0\n0\n0\n");
        c.menuProfesor();
        CHECK_CONTAINS(k.texto(), "ENSAYAR HORARIOS");
        CHECK_CONTAINS(k.texto(), "07:05  Entrada a tiempo");
        CHECK(c.getRegistros().estaVacia());
    }
    {   // opcion fuera de rango: repite; no muestra reloj simulado
        ArchivosTemporales::borrar();
        Controlador c = crear();
        Consola k("6\n0\n");
        c.menuProfesor();
        CHECK_CONTAINS(k.texto(), "El valor debe estar entre 0 y 5");
        CHECK_NOT_CONTAINS(k.texto(), "SIMULADO");
    }
}
