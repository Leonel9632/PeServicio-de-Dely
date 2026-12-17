#pragma once
#include <vector>
#include <QObject>
#include <QString>
#include "DatabaseManager.h"

class DeliveryController : public QObject
{
    Q_OBJECT
public:
    static constexpr double TARIFA_BASE = 3.0;
    static constexpr double TARIFA_POR_KM = 1.5;

    explicit DeliveryController(QObject* parent = nullptr);

    bool iniciar(const QString& rutaDb);
    QString ultimoError() const { return m_error; }

    bool iniciarSesion(const QString& usuario, const QString& clave);
    void cerrarSesion();
    bool haySesion() const { return m_sesion; }
    bool esAdmin() const { return m_sesion && m_usuario.rol == "admin"; }
    bool esCliente() const { return m_sesion && m_usuario.rol == "cliente"; }
    const Usuario& usuarioActual() const { return m_usuario; }

    const std::vector<Tienda>& tiendas() const { return m_tiendas; }
    const std::vector<Producto>& productos() const { return m_productos; }
    std::vector<Cliente> clientes() const;
    const std::vector<Repartidor>& repartidores() const { return m_repartidores; }
    std::vector<Orden> ordenes() const;
    std::vector<Transaccion> historial() { return m_db.cargarTransacciones(esCliente() ? m_usuario.nombre : QString()); }

    const Tienda* tienda(int id) const;
    const Producto* producto(int id) const;
    const Cliente* cliente(int id) const;
    const Repartidor* repartidor(int id) const;
    const Orden* orden(int id) const;
    QString nombreCliente(int id) const;
    QString nombreTienda(int id) const;
    QString nombreRepartidor(int id) const;

    bool registrarCuentaCliente(const QString& nombre, const QString& telefono, double lat, double lon,
                                const QString& usuario, const QString& clave);

    bool agregarTienda(const QString& nombre, double lat, double lon);
    bool agregarProducto(int idTienda, const QString& nombre, double precio);
    bool agregarCliente(const QString& nombre, const QString& telefono, double lat, double lon);
    bool agregarRepartidor(const QString& nombre, const QString& tipo, const QString& placa,
                           double lat, double lon);

    double calcularTarifa(double km) const { return TARIFA_BASE + km * TARIFA_POR_KM; }
    const Repartidor* repartidorMasCercano(const Ubicacion& destino) const;

    bool crearAdmin(const QString& usuario, const QString& clave);

    int confirmarOrden(Orden orden);
    bool avanzarEstado(int idOrden);

    bool exportarBD(const QString& ruta);
    bool importarBD(const QString& ruta, QString& resumen);

    bool exportarRespaldo(const QString& ruta);
    int importarRespaldo(const QString& ruta);

signals:
    void datosCambiados();
    void ordenActualizada(int idOrden);

private:
    template <class T>
    static int siguienteId(const std::vector<T>& v, int (T::*getter)() const)
    {
        int mayor = 0;
        for (const T& e : v) mayor = std::max(mayor, (e.*getter)());
        return mayor + 1;
    }
    bool validarTexto(const QString& t);
    bool fallo(const QString& msg) { m_error = msg; return false; }
    QString conUsuario(const QString& texto) const
    {
        return m_sesion ? "[" + m_usuario.nombre + "] " + texto : texto;
    }
    void registrar(const QString& texto, const QString& tipo = "registro") {m_db.insertarTransaccion(conUsuario(texto), tipo, nombreSesion());}
    QString nombreSesion() const { return m_sesion ? m_usuario.nombre : QString(); }
    QString describir(const Orden& o, const QString& evento) const;
    Repartidor* repartidorMutable(int id);
    void recargar();

    DatabaseManager m_db;
    std::vector<Tienda> m_tiendas;
    std::vector<Producto> m_productos;
    std::vector<Cliente> m_clientes;
    std::vector<Repartidor> m_repartidores;
    std::vector<Orden> m_ordenes;
    Usuario m_usuario;
    bool m_sesion = false;
    QString m_error;
};
