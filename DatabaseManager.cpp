#include "DatabaseManager.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QCryptographicHash>
#include <QRandomGenerator>

static QString hashClave(const QString& sal, const QString& clave)
{
    return QString(QCryptographicHash::hash((sal + clave).toUtf8(), QCryptographicHash::Sha256).toHex());
}

bool DatabaseManager::abrir(const QString& ruta)
{
    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_ruta = ruta;
    m_db.setDatabaseName(ruta);
    if (!m_db.open())
    {
        m_error = m_db.lastError().text();
        return false;
    }
    return crearTablas() &&
           asegurarColumna("usuarios", "id_cliente", "INTEGER NOT NULL DEFAULT 0") &&
           asegurarColumna("transacciones", "usuario", "TEXT NOT NULL DEFAULT ''");
}

bool DatabaseManager::ejecutar(const QString& sql, const QVariantList& params)
{
    QSqlQuery q(m_db);
    q.prepare(sql);
    for (const QVariant& v : params) q.addBindValue(v);
    if (!q.exec())
    {
        m_error = q.lastError().text();
        return false;
    }
    return true;
}

bool DatabaseManager::crearTablas()
{
    const QStringList sentencias = {
        "CREATE TABLE IF NOT EXISTS tiendas (id INTEGER PRIMARY KEY, nombre TEXT NOT NULL, lat REAL, lon REAL)",
        "CREATE TABLE IF NOT EXISTS productos (id INTEGER PRIMARY KEY, id_tienda INTEGER NOT NULL, "
        "nombre TEXT NOT NULL, precio REAL, disponible INTEGER DEFAULT 1, "
        "FOREIGN KEY(id_tienda) REFERENCES tiendas(id))",
        "CREATE TABLE IF NOT EXISTS clientes (id INTEGER PRIMARY KEY, nombre TEXT NOT NULL, telefono TEXT, lat REAL, lon REAL)",
        "CREATE TABLE IF NOT EXISTS repartidores (id INTEGER PRIMARY KEY, nombre TEXT NOT NULL, "
        "tipo_vehiculo TEXT, placa TEXT, lat REAL, lon REAL, disponible INTEGER DEFAULT 1)",
        "CREATE TABLE IF NOT EXISTS ordenes (id INTEGER PRIMARY KEY, id_cliente INTEGER, id_tienda INTEGER, "
        "id_repartidor INTEGER, estado TEXT, distancia REAL, tarifa REAL, subtotal REAL)",
        "CREATE TABLE IF NOT EXISTS orden_items (id INTEGER PRIMARY KEY AUTOINCREMENT, id_orden INTEGER, "
        "producto TEXT, cantidad INTEGER, precio REAL, FOREIGN KEY(id_orden) REFERENCES ordenes(id))",
        "CREATE TABLE IF NOT EXISTS usuarios (usuario TEXT PRIMARY KEY, sal TEXT NOT NULL, "
        "hash TEXT NOT NULL, rol TEXT NOT NULL, id_cliente INTEGER NOT NULL DEFAULT 0)",
        "CREATE TABLE IF NOT EXISTS transacciones (id INTEGER PRIMARY KEY AUTOINCREMENT, fecha TEXT, descripcion TEXT, "
        "tipo TEXT NOT NULL DEFAULT 'registro', usuario TEXT NOT NULL DEFAULT '')"    };
    for (const QString& s : sentencias)
        if (!ejecutar(s)) return false;
    return true;
}

bool DatabaseManager::asegurarColumna(const QString& tabla, const QString& columna, const QString& definicion)
{
    bool tiene = false;
    {
        QSqlQuery q("PRAGMA table_info(" + tabla + ")", m_db);
        while (q.next())
            if (q.value(1).toString() == columna) tiene = true;
    }
    if (tiene) return true;
    return ejecutar("ALTER TABLE " + tabla + " ADD COLUMN " + columna + " " + definicion);
}

bool DatabaseManager::migrarTipoTransaccion()
{
    bool tiene = false;
    {
        QSqlQuery q("PRAGMA table_info(transacciones)", m_db);
        while (q.next())
            if (q.value(1).toString() == "tipo") tiene = true;
    }
    if (tiene) return true;
    return ejecutar("ALTER TABLE transacciones ADD COLUMN tipo TEXT NOT NULL DEFAULT 'registro'") &&
           ejecutar("UPDATE transacciones SET tipo='sesion' WHERE descripcion LIKE '%Inicio de sesion%' "
                    "OR descripcion LIKE '%Cierre de sesion%'") &&
           ejecutar("UPDATE transacciones SET tipo='orden' WHERE descripcion LIKE 'Orden %' "
                    "OR descripcion LIKE '[%] Orden %'");
}
bool DatabaseManager::iniciarTransaccion()
{
    if (!m_db.transaction()) { m_error = m_db.lastError().text(); return false; }
    return migrarTipoTransaccion();
}
bool DatabaseManager::confirmarTransaccion()
{
    if (!m_db.commit()) { m_error = m_db.lastError().text(); return false; }
    return migrarTipoTransaccion();
}

void DatabaseManager::revertirTransaccion() { m_db.rollback(); }


bool DatabaseManager::insertarTienda(const Tienda& t)
{
    return ejecutar("INSERT INTO tiendas(id,nombre,lat,lon) VALUES(?,?,?,?)",
                    {t.id(), t.nombre(), t.ubicacion().latitud(), t.ubicacion().longitud()});
}
bool DatabaseManager::insertarProducto(const Producto& p)
{
    return ejecutar("INSERT INTO productos(id,id_tienda,nombre,precio,disponible) VALUES(?,?,?,?,?)",
                    {p.id(), p.idTienda(), p.nombre(), p.precio(), p.disponible() ? 1 : 0});
}
bool DatabaseManager::insertarCliente(const Cliente& c)
{
    return ejecutar("INSERT INTO clientes(id,nombre,telefono,lat,lon) VALUES(?,?,?,?,?)",
                    {c.id(), c.nombre(), c.telefono(), c.ubicacion().latitud(), c.ubicacion().longitud()});
}
bool DatabaseManager::insertarRepartidor(const Repartidor& r)
{
    return ejecutar("INSERT INTO repartidores(id,nombre,tipo_vehiculo,placa,lat,lon,disponible) VALUES(?,?,?,?,?,?,?)",
                    {r.id(), r.nombre(), r.vehiculo().tipo(), r.vehiculo().placa(),
                     r.ubicacion().latitud(), r.ubicacion().longitud(), r.disponible() ? 1 : 0});
}
bool DatabaseManager::actualizarRepartidor(const Repartidor& r)
{
    return ejecutar("UPDATE repartidores SET lat=?, lon=?, disponible=? WHERE id=?",
                    {r.ubicacion().latitud(), r.ubicacion().longitud(), r.disponible() ? 1 : 0, r.id()});
}
bool DatabaseManager::insertarOrden(const Orden& o)
{
    if (!ejecutar("INSERT INTO ordenes(id,id_cliente,id_tienda,id_repartidor,estado,distancia,tarifa,subtotal) "
                  "VALUES(?,?,?,?,?,?,?,?)",
                  {o.id(), o.idCliente(), o.idTienda(), o.idRepartidor(), o.estado(),
                   o.distancia(), o.tarifa(), o.subtotal()}))
        return false;
    for (const ItemOrden& i : o.items())
        if (!ejecutar("INSERT INTO orden_items(id_orden,producto,cantidad,precio) VALUES(?,?,?,?)",
                      {o.id(), i.producto(), i.cantidad(), i.precio()}))
            return false;
    return true;
}
bool DatabaseManager::actualizarOrden(const Orden& o)
{
    return ejecutar("UPDATE ordenes SET id_repartidor=?, estado=?, distancia=?, tarifa=?, subtotal=? WHERE id=?",
                    {o.idRepartidor(), o.estado(), o.distancia(), o.tarifa(), o.subtotal(), o.id()});
}
bool DatabaseManager::insertarTransaccion(const QString& descripcion, const QString& tipo, const QString& usuario)
{
    return ejecutar("INSERT INTO transacciones(fecha,descripcion,tipo,usuario) VALUES(?,?,?,?)",
                    {QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"), descripcion, tipo, usuario});
}

std::vector<Tienda> DatabaseManager::cargarTiendas()
{
    std::vector<Tienda> v;
    QSqlQuery q("SELECT id,nombre,lat,lon FROM tiendas ORDER BY id", m_db);
    while (q.next())
        v.emplace_back(q.value(0).toInt(), q.value(1).toString(),
                       Ubicacion(q.value(2).toDouble(), q.value(3).toDouble()));
    return v;
}
std::vector<Producto> DatabaseManager::cargarProductos()
{
    std::vector<Producto> v;
    QSqlQuery q("SELECT id,id_tienda,nombre,precio,disponible FROM productos ORDER BY id", m_db);
    while (q.next())
        v.emplace_back(q.value(0).toInt(), q.value(1).toInt(), q.value(2).toString(),
                       q.value(3).toDouble(), q.value(4).toInt() == 1);
    return v;
}
std::vector<Cliente> DatabaseManager::cargarClientes()
{
    std::vector<Cliente> v;
    QSqlQuery q("SELECT id,nombre,telefono,lat,lon FROM clientes ORDER BY id", m_db);
    while (q.next())
        v.emplace_back(q.value(0).toInt(), q.value(1).toString(), q.value(2).toString(),
                       Ubicacion(q.value(3).toDouble(), q.value(4).toDouble()));
    return v;
}
std::vector<Repartidor> DatabaseManager::cargarRepartidores()
{
    std::vector<Repartidor> v;
    QSqlQuery q("SELECT id,nombre,tipo_vehiculo,placa,lat,lon,disponible FROM repartidores ORDER BY id", m_db);
    while (q.next())
        v.emplace_back(q.value(0).toInt(), q.value(1).toString(),
                       Vehiculo(q.value(2).toString(), q.value(3).toString()),
                       Ubicacion(q.value(4).toDouble(), q.value(5).toDouble()),
                       q.value(6).toInt() == 1);
    return v;
}
std::vector<Orden> DatabaseManager::cargarOrdenes()
{
    std::vector<Orden> v;
    QSqlQuery q("SELECT id,id_cliente,id_tienda,id_repartidor,estado,distancia,tarifa FROM ordenes ORDER BY id", m_db);
    while (q.next())
    {
        Orden o(q.value(0).toInt(), q.value(1).toInt(), q.value(2).toInt());
        o.asignarEnvio(q.value(3).toInt(), q.value(5).toDouble(), q.value(6).toDouble());
        o.setEstado(q.value(4).toString());
        QSqlQuery qi(m_db);
        qi.prepare("SELECT producto,cantidad,precio FROM orden_items WHERE id_orden=? ORDER BY id");
        qi.addBindValue(o.id());
        if (qi.exec())
            while (qi.next())
                o.agregarItem(ItemOrden(qi.value(0).toString(), qi.value(1).toInt(), qi.value(2).toDouble()));
        v.push_back(o);
    }
    return v;
}
std::vector<Transaccion> DatabaseManager::cargarTransacciones(const QString& usuario)
{
    std::vector<Transaccion> v;
    QSqlQuery q(m_db);
    if (usuario.isEmpty())
        q.prepare("SELECT fecha,descripcion,tipo FROM transacciones ORDER BY id DESC");
    else
    {
        q.prepare("SELECT fecha,descripcion,tipo FROM transacciones WHERE usuario=? ORDER BY id DESC");
        q.addBindValue(usuario);
    }
    if (q.exec())
        while (q.next())
            v.push_back({q.value(0).toString(), q.value(1).toString(), q.value(2).toString()});
    return v;
}

bool DatabaseManager::crearUsuario(const QString& usuario, const QString& clave, const QString& rol, int idCliente)
{
    const QString sal = QString::number(QRandomGenerator::global()->generate64(), 16);
    return ejecutar("INSERT INTO usuarios(usuario,sal,hash,rol,id_cliente) VALUES(?,?,?,?,?)",
                    {usuario, sal, hashClave(sal, clave), rol, idCliente});
}
bool DatabaseManager::existeUsuario(const QString& usuario)
{
    QSqlQuery q(m_db);
    q.prepare("SELECT 1 FROM usuarios WHERE lower(usuario)=lower(?)");
    q.addBindValue(usuario);
    if (!q.exec()) { m_error = q.lastError().text(); return true; }
    return q.next();
}
bool DatabaseManager::crearCuentaCliente(const Cliente& c, const QString& usuario, const QString& clave)
{
    if (!m_db.transaction()) { m_error = m_db.lastError().text(); return false; }
    if (!insertarCliente(c) || !crearUsuario(usuario, clave, "cliente", c.id()))
    {
        m_db.rollback();
        return false;
    }
    if (!m_db.commit()) { m_error = m_db.lastError().text(); return false; }
    return true;
}
bool DatabaseManager::autenticar(const QString& usuario, const QString& clave, Usuario& salida)
{
    QSqlQuery q(m_db);
    q.prepare("SELECT sal,hash,rol,id_cliente FROM usuarios WHERE usuario=?");
    q.addBindValue(usuario);
    if (!q.exec()) { m_error = q.lastError().text(); return false; }
    if (!q.next()) return false;
    if (hashClave(q.value(0).toString(), clave) != q.value(1).toString()) return false;
    salida = {usuario, q.value(2).toString(), q.value(3).toInt()};
    return true;
}
int DatabaseManager::contarUsuarios()
{
    QSqlQuery q("SELECT COUNT(*) FROM usuarios", m_db);
    return q.next() ? q.value(0).toInt() : 0;
}

bool DatabaseManager::exportarA(const QString& ruta)
{
    if (QFileInfo(ruta).absoluteFilePath() == QFileInfo(m_ruta).absoluteFilePath())
    {
        m_error = "El destino no puede ser la base de datos en uso.";
        return false;
    }
    if (QFile::exists(ruta) && !QFile::remove(ruta))
    {
        m_error = "No se pudo reemplazar el archivo existente.";
        return false;
    }
    return ejecutar("VACUUM INTO ?", {ruta});
}

bool DatabaseManager::importarDe(const QString& ruta, QString& resumen)
{
    if (QFileInfo(ruta).canonicalFilePath() == QFileInfo(m_ruta).canonicalFilePath())
    {
        m_error = "No se puede importar la base de datos que ya esta en uso.";
        return false;
    }
    if (!ejecutar("ATTACH DATABASE ? AS origen", {ruta})) return false;

    struct Tabla { QString nombre; QString columnas; QString etiqueta; };
    const std::vector<Tabla> tablas = {
        {"tiendas", "id,nombre,lat,lon", "Tiendas"},
        {"productos", "id,id_tienda,nombre,precio,disponible", "Productos"},
        {"clientes", "id,nombre,telefono,lat,lon", "Clientes"},
        {"repartidores", "id,nombre,tipo_vehiculo,placa,lat,lon,disponible", "Repartidores"},
        {"ordenes", "id,id_cliente,id_tienda,id_repartidor,estado,distancia,tarifa,subtotal", "Ordenes"}};

    auto contar = [&](const QString& tabla)
    {
        QSqlQuery q(m_db);
        return (q.exec("SELECT COUNT(*) FROM main." + tabla) && q.next()) ? q.value(0).toInt() : 0;
    };

    bool ok = true;
    {
        QSqlQuery q(m_db);
        ok = q.exec("SELECT COUNT(*) FROM origen.sqlite_master WHERE name IN "
                    "('tiendas','productos','clientes','repartidores','ordenes','orden_items')");
        if (!ok) m_error = q.lastError().text();
        else if (!q.next() || q.value(0).toInt() != 6)
        {
            m_error = "El archivo no es una base de datos de Delivery Puno.";
            ok = false;
        }
    }

    std::vector<int> antes;
    if (ok)
    {
        for (const Tabla& t : tablas) antes.push_back(contar(t.nombre));
        ok = iniciarTransaccion();
        for (size_t i = 0; ok && i < tablas.size(); i++)
        {
            if (tablas[i].nombre == "ordenes")
                ok = ejecutar("INSERT INTO main.orden_items(id_orden,producto,cantidad,precio) "
                              "SELECT id_orden,producto,cantidad,precio FROM origen.orden_items "
                              "WHERE id_orden NOT IN (SELECT id FROM main.ordenes)");
            if (ok)
                ok = ejecutar(QString("INSERT OR IGNORE INTO main.%1(%2) SELECT %2 FROM origen.%1")
                                  .arg(tablas[i].nombre, tablas[i].columnas));
        }
        if (ok) ok = confirmarTransaccion();
        else revertirTransaccion();
    }

    const QString errorGuardado = m_error;
    ejecutar("DETACH DATABASE origen");
    m_error = errorGuardado;
    if (!ok) return false;

    QStringList partes;
    for (size_t i = 0; i < tablas.size(); i++)
        partes << QString("%1: +%2").arg(tablas[i].etiqueta).arg(contar(tablas[i].nombre) - antes[i]);
    resumen = partes.join(", ");
    return true;
}
