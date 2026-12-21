#include "Aula.h"

Aula::Aula() : nrc(""), idMateria(""), cedulaProfesor(""), dia(LUNES), horario(), codigoBloque("") {}

Aula::Aula(std::string nrc, std::string idMateria, std::string cedulaProfesor,
           DiaSemana dia, IntervaloHorario horario, std::string codigoBloque)
    : nrc(nrc), idMateria(idMateria), cedulaProfesor(cedulaProfesor), dia(dia), horario(horario),
      codigoBloque(codigoBloque) {}

std::string Aula::getNrc() const { return nrc; }
void Aula::setNrc(std::string newNrc) { nrc = newNrc; }

std::string Aula::getIdMateria() const { return idMateria; }
void Aula::setIdMateria(std::string newIdMateria) { idMateria = newIdMateria; }

std::string Aula::getCedulaProfesor() const { return cedulaProfesor; }
void Aula::setCedulaProfesor(std::string newCedulaProfesor) { cedulaProfesor = newCedulaProfesor; }

DiaSemana Aula::getDia() const { return dia; }
void Aula::setDia(DiaSemana newDia) { dia = newDia; }

IntervaloHorario Aula::getHorario() const { return horario; }
void Aula::setHorario(IntervaloHorario newHorario) { horario = newHorario; }

std::string Aula::getCodigoBloque() const { return codigoBloque; }
void Aula::setCodigoBloque(std::string newCodigoBloque) { codigoBloque = newCodigoBloque; }
bool Aula::tieneBloque() const { return !codigoBloque.empty(); }

void Aula::asignarProfesor(std::string cedula) {
    this->cedulaProfesor = cedula;
}

bool Aula::tieneCruce(const std::string& cedula, DiaSemana otroDia, const IntervaloHorario& f) const {
    return cedulaProfesor == cedula && ocupaHorario(otroDia, f);
}

bool Aula::ocupaHorario(DiaSemana otroDia, const IntervaloHorario& f) const {
    return dia == otroDia && horario.seCruzaCon(f);
}
