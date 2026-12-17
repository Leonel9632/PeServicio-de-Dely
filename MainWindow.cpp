#include "MainWindow.h"
#include "DeliveryController.h"
#include "MapWidget.h"

#include <QTabWidget>
#include <QTableWidget>
#include <QHeaderView>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QComboBox>
#include <QLabel>
#include <QTextEdit>
#include <QPushButton>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QGroupBox>
#include <QMessageBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QMenuBar>
#include <QStatusBar>
#include <algorithm>

namespace
{
QTableWidget* nuevaTabla(const QStringList& cabeceras)
{
    auto* t = new QTableWidget(0, cabeceras.size());
    t->setHorizontalHeaderLabels(cabeceras);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setAlternatingRowColors(true);
    t->verticalHeader()->setVisible(false);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    return t;
}

void llenarTabla(QTableWidget* t, const std::vector<QStringList>& filas)
{
    t->setRowCount(static_cast<int>(filas.size()));
    for (int r = 0; r < t->rowCount(); r++)
        for (int c = 0; c < filas[r].size(); c++)
            t->setItem(r, c, new QTableWidgetItem(filas[r][c]));
}

QDoubleSpinBox* nuevoSpin(double min, double max, double valor, int dec = 6)
{
    auto* s = new QDoubleSpinBox;
    s->setRange(min, max);
    s->setDecimals(dec);
    s->setValue(valor);
    return s;
}

QString soles(double v) { return "S/ " + QString::number(v, 'f', 2); }
}

MainWindow::MainWindow(DeliveryController* controlador, QWidget* parent)
    : QMainWindow(parent), m_ctrl(controlador)
{
    setWindowTitle(QString("Delivery Puno - %1 (%2)").arg(m_ctrl->usuarioActual().nombre, m_ctrl->usuarioActual().rol));
    resize(1200, 720);

    m_tabs = new QTabWidget;
    m_tabs->addTab(crearTabEntidades(), "1. Entidades");
    m_tabs->addTab(crearTabOrden(), "2. Nueva orden");
    m_tabs->addTab(crearTabSeguimiento(), "3. Seguimiento y mapa");
    m_tabs->addTab(crearTabHistorial(), "4. Historial");
    setCentralWidget(m_tabs);

    QMenu* archivo = menuBar()->addMenu("&Archivo");
    QAction* aGuardar = archivo->addAction("Guardar base de datos (.db)...", this, &MainWindow::guardarBD);
    aGuardar->setEnabled(!m_ctrl->esCliente());
    QAction* aCargar = archivo->addAction("Cargar base de datos (.db)...", this, &MainWindow::cargarBD);
    aCargar->setEnabled(m_ctrl->esAdmin());
    archivo->addSeparator();
    archivo->addAction("Cerrar sesion", this, [this] { m_cerrarSesion = true; close(); });
    archivo->addAction("Salir", this, &QWidget::close);

    if (!m_ctrl->esAdmin())
    {
        m_tabs->setTabEnabled(0, false);
        m_tabs->setCurrentIndex(1);
    }
    if (m_ctrl->esCliente())
    {
        m_cmbCliente->setEnabled(false);
        m_btnAvanzar->hide();
        m_btnSimular->hide();
    }

    connect(m_ctrl, &DeliveryController::datosCambiados, this, &MainWindow::refrescarTodo);
    connect(&m_timer, &QTimer::timeout, this, &MainWindow::pasoSimulacion);

    refrescarTodo();
    statusBar()->showMessage(QString("Sesion: %1 (%2)").arg(m_ctrl->usuarioActual().nombre, m_ctrl->usuarioActual().rol));
}

void MainWindow::guardarBD()
{
    QString ruta = QFileDialog::getSaveFileName(this, "Guardar base de datos", "delivery.db",
                                                "Base de datos SQLite (*.db)");
    if (ruta.isEmpty()) return;
    if (QFileInfo(ruta).suffix().isEmpty()) ruta += ".db";
    if (!m_ctrl->exportarBD(ruta)) { error(m_ctrl->ultimoError()); return; }
    statusBar()->showMessage("Base de datos guardada en " + ruta, 5000);
}

void MainWindow::cargarBD()
{
    const QString ruta = QFileDialog::getOpenFileName(this, "Cargar base de datos", QString(),
                                                      "Base de datos SQLite (*.db)");
    if (ruta.isEmpty()) return;
    QString resumen;
    if (!m_ctrl->importarBD(ruta, resumen)) { error(m_ctrl->ultimoError()); return; }
    QMessageBox::information(this, "Base de datos cargada", "Registros nuevos agregados:\n" + resumen);
}

void MainWindow::error(const QString& msg) { QMessageBox::warning(this, "No se pudo completar", msg); }

QWidget* MainWindow::crearTabEntidades()
{
    auto* tabs = new QTabWidget;

    auto crearPagina = [&](const QString& titulo, QFormLayout* form, const QString& textoBoton,
                           void (MainWindow::*slot)(), QTableWidget* tabla)
    {
        auto* w = new QWidget;
        auto* lay = new QVBoxLayout(w);
        auto* box = new QGroupBox("Nuevo registro");
        auto* boxLay = new QVBoxLayout(box);
        boxLay->addLayout(form);
        auto* btn = new QPushButton(textoBoton);
        connect(btn, &QPushButton::clicked, this, slot);
        boxLay->addWidget(btn, 0, Qt::AlignLeft);
        lay->addWidget(box);
        lay->addWidget(tabla, 1);
        tabs->addTab(w, titulo);
    };

    m_tiNombre = new QLineEdit;
    m_tiLat = nuevoSpin(-90, 90, 0.0);
    m_tiLon = nuevoSpin(-180, 180, 0.0);
    auto* f1 = new QFormLayout;
    f1->addRow("Nombre:", m_tiNombre);
    f1->addRow("Latitud GPS:", m_tiLat);
    f1->addRow("Longitud GPS:", m_tiLon);
    m_tablaTiendas = nuevaTabla({"ID", "Nombre", "Ubicacion GPS"});
    crearPagina("Tiendas", f1, "Registrar tienda", &MainWindow::registrarTienda, m_tablaTiendas);

    m_prTienda = new QComboBox;
    m_prNombre = new QLineEdit;
    m_prPrecio = nuevoSpin(0.0, 100000, 10.0, 2);
    auto* f2 = new QFormLayout;
    f2->addRow("Tienda:", m_prTienda);
    f2->addRow("Producto:", m_prNombre);
    f2->addRow("Precio (S/):", m_prPrecio);
    m_tablaProductos = nuevaTabla({"ID", "Tienda", "Producto", "Precio"});
    crearPagina("Menu / Productos", f2, "Registrar producto", &MainWindow::registrarProducto, m_tablaProductos);

    m_clNombre = new QLineEdit;
    m_clTelefono = new QLineEdit;
    m_clLat = nuevoSpin(-90, 90, 0.0);
    m_clLon = nuevoSpin(-180, 180, 0.0);
    auto* f3 = new QFormLayout;
    f3->addRow("Nombre:", m_clNombre);
    f3->addRow("Telefono:", m_clTelefono);
    f3->addRow("Latitud GPS:", m_clLat);
    f3->addRow("Longitud GPS:", m_clLon);
    m_tablaClientes = nuevaTabla({"ID", "Nombre", "Telefono", "Ubicacion GPS"});
    crearPagina("Clientes", f3, "Registrar cliente", &MainWindow::registrarCliente, m_tablaClientes);

    m_reNombre = new QLineEdit;
    m_reTipo = new QLineEdit;
    m_reTipo->setPlaceholderText("Moto, bicicleta, auto...");
    m_rePlaca = new QLineEdit;
    m_reLat = nuevoSpin(-90, 90, 0.0);
    m_reLon = nuevoSpin(-180, 180, 0.0);
    auto* f4 = new QFormLayout;
    f4->addRow("Nombre:", m_reNombre);
    f4->addRow("Vehiculo:", m_reTipo);
    f4->addRow("Placa:", m_rePlaca);
    f4->addRow("Latitud GPS:", m_reLat);
    f4->addRow("Longitud GPS:", m_reLon);
    m_tablaRepartidores = nuevaTabla({"ID", "Nombre", "Vehiculo", "Estado", "Ubicacion GPS"});
    crearPagina("Repartidores", f4, "Registrar repartidor", &MainWindow::registrarRepartidor, m_tablaRepartidores);

    return tabs;
}

void MainWindow::registrarTienda()
{
    if (!m_ctrl->agregarTienda(m_tiNombre->text(), m_tiLat->value(), m_tiLon->value())) { error(m_ctrl->ultimoError()); return; }
    m_tiNombre->clear();
    statusBar()->showMessage("Tienda registrada.", 4000);
}
void MainWindow::registrarProducto()
{
    if (!m_ctrl->agregarProducto(m_prTienda->currentData().toInt(), m_prNombre->text(), m_prPrecio->value())) { error(m_ctrl->ultimoError()); return; }
    m_prNombre->clear();
    statusBar()->showMessage("Producto registrado.", 4000);
}
void MainWindow::registrarCliente()
{
    if (!m_ctrl->agregarCliente(m_clNombre->text(), m_clTelefono->text(), m_clLat->value(), m_clLon->value())) { error(m_ctrl->ultimoError()); return; }
    m_clNombre->clear(); m_clTelefono->clear();
    statusBar()->showMessage("Cliente registrado.", 4000);
}
void MainWindow::registrarRepartidor()
{
    if (!m_ctrl->agregarRepartidor(m_reNombre->text(), m_reTipo->text(), m_rePlaca->text(), m_reLat->value(), m_reLon->value())) { error(m_ctrl->ultimoError()); return; }
    m_reNombre->clear(); m_reTipo->clear(); m_rePlaca->clear();
    statusBar()->showMessage("Repartidor registrado.", 4000);
}



QWidget* MainWindow::crearTabOrden()
{
    auto* w = new QWidget;
    auto* lay = new QVBoxLayout(w);

    auto* top = new QFormLayout;
    m_cmbCliente = new QComboBox;
    m_cmbTienda = new QComboBox;
    top->addRow("Cliente:", m_cmbCliente);
    top->addRow("Tienda:", m_cmbTienda);
    lay->addLayout(top);

    auto* cols = new QHBoxLayout;

    auto* menuBox = new QGroupBox("Menu de la tienda");
    auto* menuLay = new QVBoxLayout(menuBox);
    m_tablaMenu = nuevaTabla({"ID", "Producto", "Precio"});
    m_spinCantidad = new QSpinBox;
    m_spinCantidad->setRange(1, 99);
    auto* btnAdd = new QPushButton("Agregar al carrito");
    auto* addLay = new QHBoxLayout;
    addLay->addWidget(new QLabel("Cantidad:"));
    addLay->addWidget(m_spinCantidad);
    addLay->addWidget(btnAdd);
    addLay->addStretch();
    menuLay->addWidget(m_tablaMenu);
    menuLay->addLayout(addLay);

    auto* cartBox = new QGroupBox("Carrito");
    auto* cartLay = new QVBoxLayout(cartBox);
    m_tablaCarrito = nuevaTabla({"Producto", "Cant.", "Precio", "Subtotal"});
    auto* btnQuitar = new QPushButton("Quitar seleccionado");
    m_lblSubtotal = new QLabel;
    cartLay->addWidget(m_tablaCarrito);
    cartLay->addWidget(m_lblSubtotal);
    cartLay->addWidget(btnQuitar, 0, Qt::AlignLeft);

    cols->addWidget(menuBox, 1);
    cols->addWidget(cartBox, 1);
    lay->addLayout(cols, 1);

    m_lblEstimado = new QLabel;
    m_lblEstimado->setWordWrap(true);
    auto* btnConfirmar = new QPushButton("Confirmar orden y asignar repartidor");
    btnConfirmar->setMinimumHeight(36);
    lay->addWidget(m_lblEstimado);
    lay->addWidget(btnConfirmar);

    connect(m_cmbTienda, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::alCambiarTienda);
    connect(m_cmbCliente, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::actualizarEstimado);
    connect(btnAdd, &QPushButton::clicked, this, &MainWindow::agregarAlCarrito);
    connect(m_tablaMenu, &QTableWidget::cellDoubleClicked, this, &MainWindow::agregarAlCarrito);
    connect(btnQuitar, &QPushButton::clicked, this, &MainWindow::quitarDelCarrito);
    connect(btnConfirmar, &QPushButton::clicked, this, &MainWindow::confirmarOrden);
    return w;
}

void MainWindow::alCambiarTienda()
{
    m_carrito.vaciar();
    refrescarMenu();
    refrescarCarrito();
    actualizarEstimado();
}

void MainWindow::refrescarMenu()
{
    const int idTienda = m_cmbTienda->currentData().toInt();
    std::vector<QStringList> filas;
    for (const Producto& p : m_ctrl->productos())
        if (p.idTienda() == idTienda && p.disponible())
            filas.push_back({QString::number(p.id()), p.nombre(), soles(p.precio())});
    llenarTabla(m_tablaMenu, filas);
}

void MainWindow::refrescarCarrito()
{
    std::vector<QStringList> filas;
    for (const ItemOrden& i : m_carrito.items())
        filas.push_back({i.producto(), QString::number(i.cantidad()), soles(i.precio()), soles(i.subtotal())});
    llenarTabla(m_tablaCarrito, filas);
    m_lblSubtotal->setText("Subtotal: <b>" + soles(m_carrito.subtotal()) + "</b>");
}

void MainWindow::actualizarEstimado()
{
    const Tienda* t = m_ctrl->tienda(m_cmbTienda->currentData().toInt());
    const Cliente* c = m_ctrl->cliente(m_cmbCliente->currentData().toInt());
    if (!t || !c) { m_lblEstimado->setText("Registre al menos una tienda y un cliente."); return; }

    double km = t->ubicacion().distanciaA(c->ubicacion());
    double tarifa = m_ctrl->calcularTarifa(km);
    QString txt = QString("Distancia tienda -> cliente: <b>%1 km</b> | Tarifa de entrega: <b>%2</b> | Total estimado: <b>%3</b><br>")
                      .arg(km, 0, 'f', 2).arg(soles(tarifa)).arg(soles(m_carrito.subtotal() + tarifa));
    if (const Repartidor* r = m_ctrl->repartidorMasCercano(t->ubicacion()))
        txt += QString("Repartidor mas cercano: <b>%1</b> (a %2 km de la tienda)")
                   .arg(r->nombre()).arg(r->ubicacion().distanciaA(t->ubicacion()), 0, 'f', 2);
    else
        txt += "<span style='color:#c0392b'>No hay repartidores disponibles.</span>";
    m_lblEstimado->setText(txt);
}

void MainWindow::agregarAlCarrito()
{
    int fila = m_tablaMenu->currentRow();
    if (fila < 0) { error("Seleccione un producto del menu."); return; }
    const Producto* p = m_ctrl->producto(m_tablaMenu->item(fila, 0)->text().toInt());
    if (!p) return;
    if (!m_carrito.agregarItem(ItemOrden(p->nombre(), m_spinCantidad->value(), p->precio())))
    {
        error(QString("El carrito esta lleno (maximo %1 productos distintos).").arg(Orden::MAX_ITEMS));
        return;
    }
    refrescarCarrito();
    actualizarEstimado();
}

void MainWindow::quitarDelCarrito()
{
    int fila = m_tablaCarrito->currentRow();
    if (fila < 0) return;
    m_carrito.quitarItem(static_cast<size_t>(fila));
    refrescarCarrito();
    actualizarEstimado();
}

void MainWindow::confirmarOrden()
{
    if (m_carrito.items().empty()) { error("El carrito esta vacio."); return; }
    Orden o(0, m_cmbCliente->currentData().toInt(), m_cmbTienda->currentData().toInt());
    for (const ItemOrden& i : m_carrito.items()) o.agregarItem(i);

    int id = m_ctrl->confirmarOrden(o);
    if (id == 0) { error(m_ctrl->ultimoError()); return; }

    m_carrito.vaciar();
    refrescarCarrito();
    actualizarEstimado();
    const Orden* creada = m_ctrl->orden(id);
    QMessageBox::information(this, "Orden creada",
        QString("Orden #%1 creada.\nRepartidor asignado: %2\nDistancia: %3 km\nTarifa: %4\nTotal: %5")
            .arg(id).arg(m_ctrl->nombreRepartidor(creada->idRepartidor()))
            .arg(creada->distancia(), 0, 'f', 2).arg(soles(creada->tarifa())).arg(soles(creada->total())));
    m_tabs->setCurrentIndex(2);
    for (int r = 0; r < m_tablaOrdenes->rowCount(); r++)
        if (m_tablaOrdenes->item(r, 0)->text().toInt() == id) m_tablaOrdenes->selectRow(r);
}



QWidget* MainWindow::crearTabSeguimiento()
{
    auto* split = new QSplitter(Qt::Horizontal);

    auto* izq = new QWidget;
    auto* lay = new QVBoxLayout(izq);
    m_tablaOrdenes = nuevaTabla({"ID", "Cliente", "Tienda", "Repartidor", "Dist. km", "Tarifa", "Total", "Estado"});
    m_lblFases = new QLabel;
    m_lblFases->setTextFormat(Qt::RichText);
    m_lblFases->setStyleSheet("padding:6px; font-size:14px;");
    m_txtDetalle = new QTextEdit;
    m_txtDetalle->setReadOnly(true);
    m_btnAvanzar = new QPushButton("Avanzar estado");
    m_btnSimular = new QPushButton("Simular ciclo completo");
    auto* btns = new QHBoxLayout;
    btns->addWidget(m_btnAvanzar);
    btns->addWidget(m_btnSimular);
    lay->addWidget(m_tablaOrdenes, 2);
    lay->addWidget(m_lblFases);
    lay->addLayout(btns);
    lay->addWidget(m_txtDetalle, 1);

    m_mapa = new MapWidget(m_ctrl);
    split->addWidget(izq);
    split->addWidget(m_mapa);
    split->setStretchFactor(0, 3);
    split->setStretchFactor(1, 2);

    connect(m_tablaOrdenes, &QTableWidget::itemSelectionChanged, this, &MainWindow::mostrarDetalleOrden);
    connect(m_btnAvanzar, &QPushButton::clicked, this, &MainWindow::avanzarEstado);
    connect(m_btnSimular, &QPushButton::clicked, this, &MainWindow::simularCiclo);
    return split;
}

int MainWindow::ordenSeleccionada() const
{
    int fila = m_tablaOrdenes->currentRow();
    return fila < 0 ? 0 : m_tablaOrdenes->item(fila, 0)->text().toInt();
}

void MainWindow::refrescarOrdenes()
{
    const int seleccionada = ordenSeleccionada();
    std::vector<QStringList> filas;
    for (const Orden& o : m_ctrl->ordenes())
        filas.push_back({QString::number(o.id()), m_ctrl->nombreCliente(o.idCliente()),
                         m_ctrl->nombreTienda(o.idTienda()), m_ctrl->nombreRepartidor(o.idRepartidor()),
                         QString::number(o.distancia(), 'f', 2), soles(o.tarifa()), soles(o.total()), o.estado()});
    m_tablaOrdenes->blockSignals(true);
    llenarTabla(m_tablaOrdenes, filas);
    for (int r = 0; r < m_tablaOrdenes->rowCount(); r++)
        if (m_tablaOrdenes->item(r, 0)->text().toInt() == seleccionada) m_tablaOrdenes->selectRow(r);
    m_tablaOrdenes->blockSignals(false);
    mostrarDetalleOrden();
}

void MainWindow::mostrarDetalleOrden()
{
    const Orden* o = m_ctrl->orden(ordenSeleccionada());
    m_mapa->setOrden(o ? o->id() : 0);
    if (!o)
    {
        m_lblFases->setText("Seleccione una orden para ver su ciclo de vida.");
        m_txtDetalle->clear();
        m_btnAvanzar->setEnabled(false);
        m_btnSimular->setEnabled(false);
        return;
    }
    QStringList fases;
    for (const QString& f : Orden::fases())
        fases << (f == o->estado() ? "<b style='color:#d35400'>[" + f + "]</b>" : f);
    m_lblFases->setText("Ciclo: " + fases.join(" &rarr; "));

    QString html = QString("<b>Orden #%1</b><br>Cliente: %2<br>Tienda: %3<br>Repartidor: %4<br><br><b>Productos</b><br>")
                       .arg(o->id()).arg(m_ctrl->nombreCliente(o->idCliente()))
                       .arg(m_ctrl->nombreTienda(o->idTienda())).arg(m_ctrl->nombreRepartidor(o->idRepartidor()));
    for (const ItemOrden& i : o->items())
        html += QString("&nbsp;&nbsp;%1 x %2 = %3<br>").arg(i.producto()).arg(i.cantidad()).arg(soles(i.subtotal()));
    html += QString("<br>Subtotal: %1<br>Distancia: %2 km<br>Tarifa: %3<br><b>Total: %4</b>")
                .arg(soles(o->subtotal())).arg(o->distancia(), 0, 'f', 2).arg(soles(o->tarifa())).arg(soles(o->total()));
    m_txtDetalle->setHtml(html);

    const bool entregada = o->estado() == "Entregado";
    const bool simulando = m_timer.isActive();
    m_btnAvanzar->setEnabled(!entregada && !simulando);
    m_btnSimular->setEnabled(!entregada && !simulando);
}

void MainWindow::avanzarEstado()
{
    int id = ordenSeleccionada();
    if (id == 0) { error("Seleccione una orden."); return; }
    if (!m_ctrl->avanzarEstado(id)) error(m_ctrl->ultimoError());
}

void MainWindow::simularCiclo()
{
    m_idSimulacion = ordenSeleccionada();
    if (m_idSimulacion == 0) { error("Seleccione una orden."); return; }
    m_btnAvanzar->setEnabled(false);
    m_btnSimular->setEnabled(false);
    m_timer.start(1000);
}

void MainWindow::pasoSimulacion()
{
    if (!m_ctrl->avanzarEstado(m_idSimulacion))
    {
        m_timer.stop();
        mostrarDetalleOrden();
        statusBar()->showMessage("Simulacion finalizada: orden entregada.", 5000);
        return;
    }
    const Orden* o = m_ctrl->orden(m_idSimulacion);
    if (o && o->estado() == "Entregado")
    {
        m_timer.stop();
        mostrarDetalleOrden();
        statusBar()->showMessage("Orden entregada. El repartidor vuelve a estar disponible.", 5000);
    }
}

QWidget* MainWindow::crearTabHistorial()
{
    auto* w = new QWidget;
    auto* lay = new QVBoxLayout(w);
    m_tablaHistorial = nuevaTabla({"Fecha", "Transaccion"});
    m_tablaHistorial->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_tablaHistorial->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    lay->addWidget(new QLabel("Transacciones guardadas en la base de datos (mas recientes primero):"));
    lay->addWidget(m_tablaHistorial);
    return w;
}

void MainWindow::refrescarHistorial()
{
    std::vector<QStringList> filas;
    for (const Transaccion& t : m_ctrl->historial()) filas.push_back({t.fecha, t.descripcion});
    llenarTabla(m_tablaHistorial, filas);
}

void MainWindow::refrescarCombos()
{
    auto recargar = [](QComboBox* cmb, auto&& llenar)
    {
        const QVariant previo = cmb->currentData();
        cmb->blockSignals(true);
        cmb->clear();
        llenar(cmb);
        int i = cmb->findData(previo);
        cmb->setCurrentIndex(i >= 0 ? i : (cmb->count() ? 0 : -1));
        cmb->blockSignals(false);
    };
    recargar(m_cmbCliente, [&](QComboBox* c) { for (const auto& x : m_ctrl->clientes()) c->addItem(x.nombre(), x.id()); });
    recargar(m_cmbTienda, [&](QComboBox* c) { for (const auto& x : m_ctrl->tiendas()) c->addItem(x.nombre(), x.id()); });
    recargar(m_prTienda, [&](QComboBox* c) { for (const auto& x : m_ctrl->tiendas()) c->addItem(x.nombre(), x.id()); });
}

void MainWindow::refrescarTablasEntidades()
{
    std::vector<QStringList> f;
    for (const auto& t : m_ctrl->tiendas()) f.push_back({QString::number(t.id()), t.nombre(), t.ubicacion().texto()});
    llenarTabla(m_tablaTiendas, f);

    f.clear();
    for (const auto& p : m_ctrl->productos())
        f.push_back({QString::number(p.id()), m_ctrl->nombreTienda(p.idTienda()), p.nombre(), soles(p.precio())});
    llenarTabla(m_tablaProductos, f);

    f.clear();
    for (const auto& c : m_ctrl->clientes())
        f.push_back({QString::number(c.id()), c.nombre(), c.telefono(), c.ubicacion().texto()});
    llenarTabla(m_tablaClientes, f);

    f.clear();
    for (const auto& r : m_ctrl->repartidores())
        f.push_back({QString::number(r.id()), r.nombre(), r.vehiculo().texto(),
                     r.disponible() ? "Disponible" : "Ocupado", r.ubicacion().texto()});
    llenarTabla(m_tablaRepartidores, f);
}

void MainWindow::refrescarTodo()
{
    refrescarCombos();
    refrescarTablasEntidades();
    refrescarMenu();
    refrescarOrdenes();
    refrescarHistorial();
    actualizarEstimado();
    m_mapa->update();
}