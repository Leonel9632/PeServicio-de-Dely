#pragma once
#include <vector>
#include <QString>
#include <QVariantList>
#include <QSqlDatabase>
#include "Tienda.h"
#include "Producto.h"
#include "Cliente.h"
#include "Repartidor.h"
#include "Orden.h"

struct Usuario
{
    QString nombre;
    QString rol;
    int idCliente = 0;
};

struct Transaccion
{
    QString fecha;
    QString descripcion;
    QString tipo;
};

class DatabaseManager
{
public:
    bool abrir(const QString& ruta);
    QString error() const { return m_error; }

    bool iniciarTransaccion();
    bool confirmarTransaccion();
    void revertirTransaccion();

    bool insertarTienda(const Tienda& t);
    bool insertarProducto(const Producto& p);
    bool insertarCliente(const Cliente& c);
    bool insertarRepartidor(const Repartidor& r);
    bool actualizarRepartidor(const Repartidor& r);
    bool insertarOrden(const Orden& o);
    bool actualizarOrden(const Orden& o);
    bool insertarTransaccion(const QString& descripcion, const QString& tipo = "registro", const QString& usuario = QString());

    bool crearUsuario(const QString& usuario, const QString& clave, const QString& rol, int idCliente = 0);
    bool existeUsuario(const QString& usuario);
    bool crearCuentaCliente(const Cliente& c, const QString& usuario, const QString& clave);
    bool autenticar(const QString& usuario, const QString& clave, Usuario& salida);
    int contarUsuarios();

    bool exportarA(const QString& ruta);
    bool importarDe(const QString& ruta, QString& resumen);

    std::vector<Tienda> cargarTiendas();
    std::vector<Producto> cargarProductos();
    std::vector<Cliente> cargarClientes();
    std::vector<Repartidor> cargarRepartidores();
    std::vector<Orden> cargarOrdenes();
    std::vector<Transaccion> cargarTransacciones(const QString& usuario = QString());

private:
    bool crearTablas();
    bool migrarTipoTransaccion();
    bool asegurarColumna(const QString& tabla, const QString& columna, const QString& definicion);
    bool ejecutar(const QString& sql, const QVariantList& params = {});

    QSqlDatabase m_db;
    QString m_error;
    QString m_ruta;
};
