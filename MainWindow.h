#pragma once
#include <QMainWindow>
#include <QTimer>
#include "Orden.h"

class DeliveryController;
class MapWidget;
class QTableWidget;
class QLineEdit;
class QDoubleSpinBox;
class QSpinBox;
class QComboBox;
class QLabel;
class QTextEdit;
class QPushButton;
class QTabWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(DeliveryController* controlador, QWidget* parent = nullptr);
    bool cerrarSesionSolicitada() const { return m_cerrarSesion; }

private slots:
    void registrarTienda();
    void registrarProducto();
    void registrarCliente();
    void registrarRepartidor();

    void refrescarTodo();
    void alCambiarTienda();
    void actualizarEstimado();
    void agregarAlCarrito();
    void quitarDelCarrito();
    void confirmarOrden();

    void mostrarDetalleOrden();
    void avanzarEstado();
    void simularCiclo();
    void pasoSimulacion();

    void guardarBD();
    void cargarBD();

private:
    QWidget* crearTabEntidades();
    QWidget* crearTabOrden();
    QWidget* crearTabSeguimiento();
    QWidget* crearTabHistorial();

    void refrescarCombos();
    void refrescarTablasEntidades();
    void refrescarMenu();
    void refrescarCarrito();
    void refrescarOrdenes();
    void refrescarHistorial();
    int ordenSeleccionada() const;
    void error(const QString& msg);

    DeliveryController* m_ctrl;
    Orden m_carrito;
    QTimer m_timer;
    int m_idSimulacion = 0;
    bool m_cerrarSesion = false;

    QTabWidget* m_tabs;
    // Entidades
    QLineEdit *m_tiNombre, *m_prNombre, *m_clNombre, *m_clTelefono, *m_reNombre, *m_reTipo, *m_rePlaca;
    QDoubleSpinBox *m_tiLat, *m_tiLon, *m_prPrecio, *m_clLat, *m_clLon, *m_reLat, *m_reLon;
    QComboBox* m_prTienda;
    QTableWidget *m_tablaTiendas, *m_tablaProductos, *m_tablaClientes, *m_tablaRepartidores;
    // Orden
    QComboBox *m_cmbCliente, *m_cmbTienda;
    QTableWidget *m_tablaMenu, *m_tablaCarrito;
    QSpinBox* m_spinCantidad;
    QLabel *m_lblEstimado, *m_lblSubtotal;
    // Seguimiento
    QTableWidget* m_tablaOrdenes;
    QLabel* m_lblFases;
    QTextEdit* m_txtDetalle;
    QPushButton *m_btnAvanzar, *m_btnSimular;
    MapWidget* m_mapa;
    // Historial
    QTableWidget* m_tablaHistorial;
};
