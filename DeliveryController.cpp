#include "DeliveryController.h"
#include <algorithm>
#include <iterator>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>

namespace
{
template <class T>
const T* buscarPorId(const std::vector<T>& v, int id)
{
    auto it = std::find_if(v.begin(), v.end(), [id](const T& e) { return e.id() == id; });
    return it == v.end() ? nullptr : &*it;
}
}

DeliveryController::DeliveryController(QObject* parent) : QObject(parent) {}

bool DeliveryController::iniciar(const QString& rutaDb)
{
    if (!m_db.abrir(rutaDb)) return fallo(m_db.error());
    recargar();
    if (m_db.contarUsuarios() == 0)
    {
        m_db.crearUsuario("admin", "admin123", "admin");
        m_db.crearUsuario("operador", "operador123", "operador");
    }
    emit datosCambiados();
    return true;
}

bool DeliveryController::crearAdmin(const QString& usuario, const QString& clave)
{
    if (!esAdmin()) return fallo("Solo el administrador puede crear otros administradores.");
    const QString u = usuario.trimmed();
    if (u.size() < 3 || u.contains(' ')) return fallo("El usuario debe tener al menos 3 caracteres y no contener espacios.");
    if (clave.size() < 6) return fallo("La clave debe tener al menos 6 caracteres.");
    if (m_db.existeUsuario(u)) return fallo("Ese usuario ya existe.");
    if (!m_db.crearUsuario(u, clave, "admin")) return fallo(m_db.error());
    registrar("Administrador creado: " + u);
    return true;
}

void DeliveryController::recargar()
{
    m_tiendas = m_db.cargarTiendas();
    m_productos = m_db.cargarProductos();
    m_clientes = m_db.cargarClientes();
    m_repartidores = m_db.cargarRepartidores();
    m_ordenes = m_db.cargarOrdenes();
}

bool DeliveryController::iniciarSesion(const QString& usuario, const QString& clave)
{
    Usuario u;
    if (usuario.trimmed().isEmpty() || clave.isEmpty() ||
        !m_db.autenticar(usuario.trimmed(), clave, u))
        return fallo("Usuario o clave incorrectos.");
    m_usuario = u;
    m_sesion = true;
    registrar("Inicio de sesion (" + u.rol + ")", "sesion");
    return true;
}

void DeliveryController::cerrarSesion()
{
    if (m_sesion) registrar("Cierre de sesion", "sesion");
    m_sesion = false;
    m_usuario = Usuario();
}

const Tienda* DeliveryController::tienda(int id) const { return buscarPorId(m_tiendas, id); }
const Producto* DeliveryController::producto(int id) const { return buscarPorId(m_productos, id); }
const Cliente* DeliveryController::cliente(int id) const
{
    if (esCliente() && id != m_usuario.idCliente) return nullptr;
    return buscarPorId(m_clientes, id);
}
const Repartidor* DeliveryController::repartidor(int id) const { return buscarPorId(m_repartidores, id); }
const Orden* DeliveryController::orden(int id) const
{
    const Orden* o = buscarPorId(m_ordenes, id);
    if (o && esCliente() && o->idCliente() != m_usuario.idCliente) return nullptr;
    return o;
}

std::vector<Cliente> DeliveryController::clientes() const
{
    if (!esCliente()) return m_clientes;
    std::vector<Cliente> v;
    std::copy_if(m_clientes.begin(), m_clientes.end(), std::back_inserter(v),
                 [this](const Cliente& c) { return c.id() == m_usuario.idCliente; });
    return v;
}

std::vector<Orden> DeliveryController::ordenes() const
{
    if (!esCliente()) return m_ordenes;
    std::vector<Orden> v;
    std::copy_if(m_ordenes.begin(), m_ordenes.end(), std::back_inserter(v),
                 [this](const Orden& o) { return o.idCliente() == m_usuario.idCliente; });
    return v;
}

Repartidor* DeliveryController::repartidorMutable(int id)
{
    auto it = std::find_if(m_repartidores.begin(), m_repartidores.end(),
                           [id](const Repartidor& r) { return r.id() == id; });
    return it == m_repartidores.end() ? nullptr : &*it;
}

QString DeliveryController::nombreCliente(int id) const
{
    const Cliente* c = cliente(id);
    return c ? c->nombre() : "Desconocido";
}
QString DeliveryController::nombreTienda(int id) const
{
    const Tienda* t = tienda(id);
    return t ? t->nombre() : "Desconocida";
}
QString DeliveryController::nombreRepartidor(int id) const
{
    if (id == 0) return "Sin asignar";
    const Repartidor* r = repartidor(id);
    return r ? r->nombre() : "Desconocido";
}

bool DeliveryController::validarTexto(const QString& t)
{
    if (t.trimmed().isEmpty()) return fallo("El texto no puede estar vacio.");
    if (t.contains('|') || t.contains(':') || t.contains(';'))
        return fallo("No se permiten los caracteres | : ;");
    return true;
}

bool DeliveryController::registrarCuentaCliente(const QString& nombre, const QString& telefono,
                                                double lat, double lon, const QString& usuario,
                                                const QString& clave)
{
    if (!validarTexto(nombre) || !validarTexto(telefono)) return false;
    const QString u = usuario.trimmed();
    if (u.size() < 3 || u.contains(' ')) return fallo("El usuario debe tener al menos 3 caracteres y no contener espacios.");
    if (clave.size() < 6) return fallo("La clave debe tener al menos 6 caracteres.");
    if (m_db.existeUsuario(u)) return fallo("Ese usuario ya existe.");
    Cliente c(siguienteId(m_clientes, &Cliente::id), nombre.trimmed(), telefono.trimmed(), Ubicacion(lat, lon));
    if (!m_db.crearCuentaCliente(c, u, clave)) return fallo(m_db.error());
    m_clientes.push_back(c);
    if (!iniciarSesion(u, clave)) return false;
    registrar("Cuenta de cliente creada: " + c.nombre());
    emit datosCambiados();
    return true;
}

bool DeliveryController::agregarTienda(const QString& nombre, double lat, double lon)
{
    if (!esAdmin()) return fallo("Solo el administrador puede registrar entidades.");
    if (!validarTexto(nombre)) return false;
    Tienda t(siguienteId(m_tiendas, &Tienda::id), nombre.trimmed(), Ubicacion(lat, lon));
    if (!m_db.insertarTienda(t)) return fallo(m_db.error());
    m_tiendas.push_back(t);
    registrar("Tienda registrada: " + t.nombre() + " " + t.ubicacion().texto());
    emit datosCambiados();
    return true;
}

bool DeliveryController::agregarProducto(int idTienda, const QString& nombre, double precio)
{
    if (!esAdmin()) return fallo("Solo el administrador puede registrar entidades.");
    if (!tienda(idTienda)) return fallo("Seleccione una tienda valida.");
    if (!validarTexto(nombre)) return false;
    if (precio <= 0) return fallo("El precio debe ser mayor que cero.");
    Producto p(siguienteId(m_productos, &Producto::id), idTienda, nombre.trimmed(), precio, true);
    if (!m_db.insertarProducto(p)) return fallo(m_db.error());
    m_productos.push_back(p);
    registrar("Producto registrado: " + p.nombre() + " en " + nombreTienda(idTienda));
    emit datosCambiados();
    return true;
}

bool DeliveryController::agregarCliente(const QString& nombre, const QString& telefono,
                                        double lat, double lon)
{
    if (!esAdmin()) return fallo("Solo el administrador puede registrar entidades.");
    if (!validarTexto(nombre) || !validarTexto(telefono)) return false;
    Cliente c(siguienteId(m_clientes, &Cliente::id), nombre.trimmed(), telefono.trimmed(), Ubicacion(lat, lon));
    if (!m_db.insertarCliente(c)) return fallo(m_db.error());
    m_clientes.push_back(c);
    registrar("Cliente registrado: " + c.nombre() + " " + c.ubicacion().texto());
    emit datosCambiados();
    return true;
}

bool DeliveryController::agregarRepartidor(const QString& nombre, const QString& tipo,
                                           const QString& placa, double lat, double lon)
{
    if (!esAdmin()) return fallo("Solo el administrador puede registrar entidades.");
    if (!validarTexto(nombre) || !validarTexto(tipo) || !validarTexto(placa)) return false;
    Repartidor r(siguienteId(m_repartidores, &Repartidor::id), nombre.trimmed(),
                 Vehiculo(tipo.trimmed(), placa.trimmed()), Ubicacion(lat, lon), true);
    if (!m_db.insertarRepartidor(r)) return fallo(m_db.error());
    m_repartidores.push_back(r);
    registrar("Repartidor registrado: " + r.nombre() + " " + r.vehiculo().texto());
    emit datosCambiados();
    return true;
}

bool DeliveryController::exportarBD(const QString& ruta)
{
    if (!m_sesion || esCliente()) return fallo("No tiene permiso para guardar la base de datos.");
    if (!m_db.exportarA(ruta)) return fallo(m_db.error());
    registrar("Base de datos guardada en: " + QFileInfo(ruta).fileName());
    emit datosCambiados();
    return true;
}

bool DeliveryController::importarBD(const QString& ruta, QString& resumen)
{
    if (!esAdmin()) return fallo("Solo el administrador puede cargar una base de datos.");
    if (!m_db.importarDe(ruta, resumen)) return fallo(m_db.error());
    recargar();
    registrar("Base de datos cargada desde: " + QFileInfo(ruta).fileName() + " (" + resumen + ")");
    emit datosCambiados();
    return true;
}

const Repartidor* DeliveryController::repartidorMasCercano(const Ubicacion& destino) const
{
    std::vector<const Repartidor*> libres;
    for (const Repartidor& r : m_repartidores)
        if (r.disponible()) libres.push_back(&r);
    if (libres.empty()) return nullptr;
    auto mejor = std::min_element(libres.begin(), libres.end(),
        [&](const Repartidor* a, const Repartidor* b)
        { return a->ubicacion().distanciaA(destino) < b->ubicacion().distanciaA(destino); });
    return *mejor;
}

QString DeliveryController::describir(const Orden& o, const QString& evento) const
{
    return QString("Orden %1 | %2 | Cliente: %3 | Tienda: %4 | Repartidor: %5 | "
                   "Distancia: %6 km | Tarifa: S/ %7 | Total: S/ %8 | Estado: %9")
        .arg(o.id()).arg(evento).arg(nombreCliente(o.idCliente())).arg(nombreTienda(o.idTienda()))
        .arg(nombreRepartidor(o.idRepartidor())).arg(o.distancia(), 0, 'f', 2)
        .arg(o.tarifa(), 0, 'f', 2).arg(o.total(), 0, 'f', 2).arg(o.estado());
}

int DeliveryController::confirmarOrden(Orden orden)
{
    const Cliente* c = cliente(orden.idCliente());
    const Tienda* t = tienda(orden.idTienda());
    if (esCliente() && orden.idCliente() != m_usuario.idCliente) { fallo("No puede crear ordenes para otro cliente."); return 0; }
    if (!c || !t) { fallo("Cliente o tienda no valido."); return 0; }
    if (orden.items().empty()) { fallo("La orden no tiene productos."); return 0; }

    const Repartidor* cercano = repartidorMasCercano(t->ubicacion());
    if (!cercano) { fallo("No hay repartidores disponibles en este momento."); return 0; }

    double distancia = t->ubicacion().distanciaA(c->ubicacion());
    orden.setId(siguienteId(m_ordenes, &Orden::id));
    orden.asignarEnvio(cercano->id(), distancia, calcularTarifa(distancia));
    orden.setEstado("Pendiente");

    Repartidor rep = *cercano;
    rep.setDisponible(false);

    if (!m_db.iniciarTransaccion()) { fallo(m_db.error()); return 0; }
    bool ok = m_db.insertarOrden(orden) && m_db.actualizarRepartidor(rep) &&
              m_db.insertarTransaccion(conUsuario(describir(orden, "Creada")), "orden", nombreSesion());
    if (!ok)
    {
        QString e = m_db.error();
        m_db.revertirTransaccion();
        fallo(e);
        return 0;
    }
    m_db.confirmarTransaccion();

    *repartidorMutable(rep.id()) = rep;
    m_ordenes.push_back(orden);
    emit datosCambiados();
    emit ordenActualizada(orden.id());
    return orden.id();
}

bool DeliveryController::avanzarEstado(int idOrden)
{
    if (esCliente()) return fallo("Los clientes no pueden cambiar el estado de la orden.");
    auto it = std::find_if(m_ordenes.begin(), m_ordenes.end(),
                           [idOrden](const Orden& o) { return o.id() == idOrden; });
    if (it == m_ordenes.end()) return fallo("No existe la orden.");

    Orden o = *it;
    const QString anterior = o.estado();
    if (!o.avanzarEstado()) return fallo("La orden ya fue entregada.");

    Repartidor rep;
    bool actualizarRep = false;
    if (o.estado() == "Entregado")
    {
        if (const Repartidor* r = repartidor(o.idRepartidor()))
        {
            rep = *r;
            if (const Cliente* c = cliente(o.idCliente())) rep.setUbicacion(c->ubicacion());
            rep.setDisponible(true);
            actualizarRep = true;
        }
    }

    if (!m_db.iniciarTransaccion()) return fallo(m_db.error());
    bool ok = m_db.actualizarOrden(o) &&
              (!actualizarRep || m_db.actualizarRepartidor(rep)) &&
              m_db.insertarTransaccion(conUsuario(describir(o, "Estado: " + anterior + " -> " + o.estado())), "orden", nombreSesion());
    if (!ok)
    {
        QString e = m_db.error();
        m_db.revertirTransaccion();
        return fallo(e);
    }
    m_db.confirmarTransaccion();

    *it = o;
    if (actualizarRep) *repartidorMutable(rep.id()) = rep;
    emit datosCambiados();
    emit ordenActualizada(idOrden);
    return true;
}
