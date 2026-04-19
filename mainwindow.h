#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVector>
#include <QString>
#include <QMap>
#include <QListWidgetItem>
#include <QTableWidget>

class QCustomPlot;
class QLabel;
class QListWidget;
class QComboBox;
class QPushButton;
class QTableWidget;
class QCPCurve;
class QCheckBox;
class QSpinBox;
class QGroupBox;
class QCPScatterStyle;

struct DataFile {
    QString fileName;
    QString filePath;
    QStringList headers;
    QVector<QVector<double>> dataColumns;
    QVector<QStringList> stringDataColumns;
    QVector<bool> isNumericColumn;
    QListWidgetItem* listItem;
    int curveIndex;
};

struct CursorData {
    double x;
    QVector<double> yValues;
};

struct CurveSettings {
    QColor color;
    bool scatterEnabled;
    int scatterShape;
    double lineWidth;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    void setupUI();
    bool readCsvFile(const QString& filePath, DataFile& dataFile);
    bool validateHeaders(const QVector<DataFile>& files);
    void updateColumnComboBoxes();
    void updateFileListWidget();
    void plotData();
    double interpolateY(double x, const QVector<double>& xData, const QVector<double>& yData);
    void clearPlot();
    void clearAll();
    void addCursorLine(double x, const QVector<double>& yValues);
    void updateTableStructure();
    void applyCurveSettings();
    bool saveProject(const QString& filePath);
    bool loadProject(const QString& filePath);
    void fillTableData();

    QCustomPlot *m_plot;
    QListWidget *m_fileListWidget;
    QComboBox *m_xAxisComboBox;
    QComboBox *m_yAxisComboBox;
    QPushButton *m_plotButton;
    QPushButton *m_addFilesButton;
    QTableWidget *m_dataTable;

    QVector<DataFile> m_dataFiles;
    QStringList m_commonHeaders;
    QVector<QCPCurve*> m_curves;
    QVector<CursorData> m_cursorDataList;

    int m_maxCurves;
    QVector<QPair<double, QVector<double>>> m_plotData;

    QVector<CurveSettings> m_curveSettings;
    QSpinBox *m_lineWidthSpinBox;
    QComboBox *m_scatterShapeComboBox;
    QCheckBox *m_showScatterCheckBox;

    QString m_currentProjectPath;

private slots:
    void onAddFilesClicked();
    void onPlotButtonClicked();
    void onFileSelectionChanged();
    void onMousePress(QMouseEvent *event);
    void updateTableWithCursorData(double x, const QVector<double>& yValues);
    void onCurveSettingsChanged();
    void onSaveProject();
    void onLoadProject();
    void onNewProject();
};
#endif
