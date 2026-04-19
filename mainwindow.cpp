#include "mainwindow.h"
#include "qcustomplot.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QListWidget>
#include <QComboBox>
#include <QTableWidget>
#include <QFileDialog>
#include <QMessageBox>
#include <QMouseEvent>
#include <QHeaderView>
#include <QCheckBox>
#include <QApplication>
#include <QDesktopWidget>
#include <QGroupBox>
#include <QTextStream>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QProgressDialog>
#include <QItemDelegate>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_plot(nullptr)
    , m_fileListWidget(nullptr)
    , m_xAxisComboBox(nullptr)
    , m_yAxisComboBox(nullptr)
    , m_plotButton(nullptr)
    , m_addFilesButton(nullptr)
    , m_dataTable(nullptr)
    , m_maxCurves(4)
{
    setupUI();
}

MainWindow::~MainWindow()
{
}

void MainWindow::setupUI()
{
    QMenuBar *menuBar = new QMenuBar(this);
    QMenu *fileMenu = menuBar->addMenu(QString::fromUtf8("文件"));

    QAction *newAction = fileMenu->addAction(QString::fromUtf8("新建工程"));
    connect(newAction, &QAction::triggered, this, &MainWindow::onNewProject);

    QAction *openAction = fileMenu->addAction(QString::fromUtf8("打开工程"));
    connect(openAction, &QAction::triggered, this, &MainWindow::onLoadProject);

    QAction *saveAction = fileMenu->addAction(QString::fromUtf8("保存工程"));
    connect(saveAction, &QAction::triggered, this, &MainWindow::onSaveProject);

    fileMenu->addSeparator();

    QAction *exitAction = fileMenu->addAction(QString::fromUtf8("退出"));
    connect(exitAction, &QAction::triggered, this, &MainWindow::close);

    setMenuBar(menuBar);

    QHBoxLayout *mainLayout = new QHBoxLayout(this);

    QVBoxLayout *leftPanel = new QVBoxLayout();

    QGroupBox *fileGroup = new QGroupBox(QString::fromUtf8("数据文件"));
    QVBoxLayout *fileGroupLayout = new QVBoxLayout();

    m_addFilesButton = new QPushButton(QString::fromUtf8("添加文件"));
    connect(m_addFilesButton, &QPushButton::clicked, this, &MainWindow::onAddFilesClicked);
    fileGroupLayout->addWidget(m_addFilesButton);

    m_fileListWidget = new QListWidget();
    m_fileListWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    m_fileListWidget->setItemDelegate(new QItemDelegate());
    connect(m_fileListWidget, &QListWidget::itemChanged, this, &MainWindow::onFileSelectionChanged);
    fileGroupLayout->addWidget(m_fileListWidget);

    fileGroup->setLayout(fileGroupLayout);
    leftPanel->addWidget(fileGroup);

    QGroupBox *curveSettingsGroup = new QGroupBox(QString::fromUtf8("曲线设置"));
    QGridLayout *curveSettingsLayout = new QGridLayout();

    curveSettingsLayout->addWidget(new QLabel(QString::fromUtf8("曲线颜色:")), 0, 0);
    QComboBox *colorComboBox = new QComboBox();
    colorComboBox->addItem(QString::fromUtf8("红色"), QColor("#FF6B6B"));
    colorComboBox->addItem(QString::fromUtf8("青色"), QColor("#4ECDC4"));
    colorComboBox->addItem(QString::fromUtf8("蓝色"), QColor("#45B7D1"));
    colorComboBox->addItem(QString::fromUtf8("绿色"), QColor("#96CEB4"));
    colorComboBox->addItem(QString::fromUtf8("紫色"), QColor("#9B59B6"));
    colorComboBox->addItem(QString::fromUtf8("橙色"), QColor("#F39C12"));
    curveSettingsLayout->addWidget(colorComboBox, 0, 1);
    connect(colorComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onCurveSettingsChanged);

    curveSettingsLayout->addWidget(new QLabel(QString::fromUtf8("线宽:")), 1, 0);
    m_lineWidthSpinBox = new QSpinBox();
    m_lineWidthSpinBox->setRange(1, 10);
    m_lineWidthSpinBox->setValue(2);
    curveSettingsLayout->addWidget(m_lineWidthSpinBox, 1, 1);
    connect(m_lineWidthSpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MainWindow::onCurveSettingsChanged);

    curveSettingsLayout->addWidget(new QLabel(QString::fromUtf8("标记点:")), 2, 0);
    m_showScatterCheckBox = new QCheckBox(QString::fromUtf8("显示"));
    m_showScatterCheckBox->setChecked(false);
    curveSettingsLayout->addWidget(m_showScatterCheckBox, 2, 1);
    connect(m_showScatterCheckBox, &QCheckBox::toggled,
            this, &MainWindow::onCurveSettingsChanged);

    curveSettingsLayout->addWidget(new QLabel(QString::fromUtf8("标记形状:")), 3, 0);
    m_scatterShapeComboBox = new QComboBox();
    m_scatterShapeComboBox->addItem(QString::fromUtf8("圆点"), static_cast<int>(QCPScatterStyle::ssCircle));
    m_scatterShapeComboBox->addItem(QString::fromUtf8("方块"), static_cast<int>(QCPScatterStyle::ssSquare));
    m_scatterShapeComboBox->addItem(QString::fromUtf8("钻石"), static_cast<int>(QCPScatterStyle::ssDiamond));
    m_scatterShapeComboBox->addItem(QString::fromUtf8("三角形"), static_cast<int>(QCPScatterStyle::ssTriangle));
    m_scatterShapeComboBox->addItem(QString::fromUtf8("星形"), static_cast<int>(QCPScatterStyle::ssStar));
    m_scatterShapeComboBox->setEnabled(false);
    curveSettingsLayout->addWidget(m_scatterShapeComboBox, 3, 1);
    connect(m_showScatterCheckBox, &QCheckBox::toggled,
            m_scatterShapeComboBox, &QComboBox::setEnabled);
    connect(m_scatterShapeComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onCurveSettingsChanged);

    QLabel *noteLabel = new QLabel(QString::fromUtf8("提示: 点击图表添加游标"));
    noteLabel->setStyleSheet("color: gray; font-size: 10px;");
    curveSettingsLayout->addWidget(noteLabel, 4, 0, 1, 2);

    curveSettingsGroup->setLayout(curveSettingsLayout);
    leftPanel->addWidget(curveSettingsGroup);

    QGroupBox *axisGroup = new QGroupBox(QString::fromUtf8("坐标轴设置"));
    QGridLayout *axisLayout = new QGridLayout();

    axisLayout->addWidget(new QLabel(QString::fromUtf8("X轴列:")), 0, 0);
    m_xAxisComboBox = new QComboBox();
    axisLayout->addWidget(m_xAxisComboBox, 0, 1);

    axisLayout->addWidget(new QLabel(QString::fromUtf8("Y轴列:")), 1, 0);
    m_yAxisComboBox = new QComboBox();
    axisLayout->addWidget(m_yAxisComboBox, 1, 1);

    m_plotButton = new QPushButton(QString::fromUtf8("绘制曲线"));
    m_plotButton->setMinimumHeight(40);
    connect(m_plotButton, &QPushButton::clicked, this, &MainWindow::onPlotButtonClicked);
    axisLayout->addWidget(m_plotButton, 2, 0, 1, 2);

    axisGroup->setLayout(axisLayout);
    leftPanel->addWidget(axisGroup);

    leftPanel->addStretch();

    QWidget *leftWidget = new QWidget();
    leftWidget->setLayout(leftPanel);
    leftWidget->setMaximumWidth(300);
    mainLayout->addWidget(leftWidget);

    QVBoxLayout *rightPanel = new QVBoxLayout();

    m_plot = new QCustomPlot();
    m_plot->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_plot->setInteraction(QCP::iRangeZoom);
    m_plot->setInteraction(QCP::iRangeDrag);
    m_plot->axisRect()->setRangeDrag(Qt::Horizontal|Qt::Vertical);
    m_plot->axisRect()->setRangeZoom(Qt::Horizontal|Qt::Vertical);
    m_plot->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_plot, &QCustomPlot::mousePress, this, &MainWindow::onMousePress);
    rightPanel->addWidget(m_plot, 3);

    QGroupBox *tableGroup = new QGroupBox(QString::fromUtf8("游标数据"));
    QVBoxLayout *tableLayout = new QVBoxLayout();

    m_dataTable = new QTableWidget();
    m_dataTable->setColumnCount(9);
    QStringList headers;
    headers << "X" << "Y1" << "Y2" << "Y3" << "Y4" << "Y1-Y2" << "Y1-Y3" << "Y1-Y4" << "%";
    m_dataTable->setHorizontalHeaderLabels(headers);
    m_dataTable->horizontalHeader()->setStretchLastSection(true);
    m_dataTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_dataTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableLayout->addWidget(m_dataTable);

    tableGroup->setLayout(tableLayout);
    rightPanel->addWidget(tableGroup, 1);

    mainLayout->addLayout(rightPanel, 1);

    QWidget *centralWidget = new QWidget();
    centralWidget->setLayout(mainLayout);
    setCentralWidget(centralWidget);
}

bool MainWindow::readCsvFile(const QString& filePath, DataFile& dataFile)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return false;
    }

    QTextStream in(&file);

    QByteArray bom = file.read(3);
    if (!(bom.size() >= 3 && static_cast<unsigned char>(bom[0]) == 0xEF &&
          static_cast<unsigned char>(bom[1]) == 0xBB && static_cast<unsigned char>(bom[2]) == 0xBF)) {
        file.seek(0);
    }

    in.setCodec("UTF-8");

    if (in.atEnd()) {
        file.close();
        return false;
    }

    QString firstLine = in.readLine();
    QStringList headers = firstLine.split(",");
    for (int i = 0; i < headers.size(); ++i) {
        headers[i] = headers[i].trimmed();
    }
    dataFile.headers = headers;

    int colCount = headers.size();
    dataFile.dataColumns.resize(colCount);
    dataFile.stringDataColumns.resize(colCount);
    dataFile.isNumericColumn.resize(colCount);

    for (int i = 0; i < colCount; ++i) {
        dataFile.isNumericColumn[i] = true;
    }

    while (!in.atEnd()) {
        QString line = in.readLine();
        if (line.trimmed().isEmpty()) continue;
        QStringList values = line.split(",");
        for (int i = 0; i < colCount && i < values.size(); ++i) {
            QString val = values[i].trimmed();
            dataFile.stringDataColumns[i].append(val);
            bool ok;
            double num = val.toDouble(&ok);
            if (ok) {
                dataFile.dataColumns[i].append(num);
            } else {
                dataFile.isNumericColumn[i] = false;
            }
        }
    }

    file.close();
    return true;
}

bool MainWindow::validateHeaders(const QVector<DataFile>& files)
{
    if (files.isEmpty()) {
        return false;
    }

    const QStringList& firstHeaders = files[0].headers;

    for (int i = 1; i < files.size(); ++i) {
        if (files[i].headers != firstHeaders) {
            return false;
        }
    }

    return true;
}

void MainWindow::updateColumnComboBoxes()
{
    m_xAxisComboBox->clear();
    m_yAxisComboBox->clear();

    for (const QString& header : m_commonHeaders) {
        m_xAxisComboBox->addItem(header);
        m_yAxisComboBox->addItem(header);
    }

    if (m_commonHeaders.size() >= 2) {
        m_xAxisComboBox->setCurrentIndex(0);
        m_yAxisComboBox->setCurrentIndex(1);
    }
}

void MainWindow::updateFileListWidget()
{
    m_fileListWidget->blockSignals(true);
    m_fileListWidget->clear();

    for (int i = 0; i < m_dataFiles.size(); ++i) {
        QListWidgetItem *item = new QListWidgetItem();
        item->setData(Qt::UserRole, i);

        QCheckBox *checkBox = new QCheckBox(QString::fromUtf8("曲线%1: %2").arg(m_dataFiles[i].curveIndex + 1).arg(m_dataFiles[i].fileName));
        checkBox->setChecked(true);
        checkBox->setProperty("fileIndex", i);

        m_fileListWidget->addItem(item);
        m_fileListWidget->setItemWidget(item, checkBox);
    }

    m_fileListWidget->blockSignals(false);
}

void MainWindow::plotData()
{
    clearPlot();

    int xIndex = m_xAxisComboBox->currentIndex();
    int yIndex = m_yAxisComboBox->currentIndex();

    if (xIndex < 0 || yIndex < 0) {
        return;
    }

    if (m_dataFiles.isEmpty()) {
        QMessageBox::warning(this, QString::fromUtf8("警告"), QString::fromUtf8("请先添加数据文件"));
        return;
    }

    if (m_commonHeaders.isEmpty() || xIndex >= m_commonHeaders.size() || yIndex >= m_commonHeaders.size()) {
        QMessageBox::warning(this, QString::fromUtf8("警告"), QString::fromUtf8("数据文件格式不正确"));
        return;
    }

    m_plotData.clear();

    QList<QListWidgetItem*> selectedItems;
    for (int i = 0; i < m_fileListWidget->count(); ++i) {
        QListWidgetItem *item = m_fileListWidget->item(i);
        QWidget *widget = m_fileListWidget->itemWidget(item);
        if (QCheckBox *checkBox = qobject_cast<QCheckBox*>(widget)) {
            if (checkBox->isChecked()) {
                selectedItems.append(item);
            }
        }
    }

    if (selectedItems.isEmpty()) {
        QMessageBox::warning(this, QString::fromUtf8("警告"), QString::fromUtf8("请至少选择一个文件"));
        return;
    }

    int curveCount = 0;
    for (QListWidgetItem *item : selectedItems) {
        int fileIndex = item->data(Qt::UserRole).toInt();
        if (fileIndex < 0 || fileIndex >= m_dataFiles.size()) continue;

        DataFile &file = m_dataFiles[fileIndex];

        if (xIndex >= file.dataColumns.size() || yIndex >= file.dataColumns.size()) continue;
        if (!file.isNumericColumn[xIndex] || !file.isNumericColumn[yIndex]) continue;

        const QVector<double> &xData = file.dataColumns[xIndex];
        const QVector<double> &yData = file.dataColumns[yIndex];

        if (xData.isEmpty() || yData.isEmpty()) continue;

        QCPCurve *curve = new QCPCurve(m_plot->xAxis, m_plot->yAxis);
        curve->setData(xData, yData);

        CurveSettings settings = m_curveSettings[fileIndex];
        curve->setPen(QPen(settings.color, settings.lineWidth));

        QString curveName = QString::fromUtf8("曲线%1: %2").arg(file.curveIndex + 1).arg(file.fileName);
        curve->setName(curveName);

        if (settings.scatterEnabled) {
            curve->setScatterStyle(QCPScatterStyle(static_cast<QCPScatterStyle::ScatterShape>(settings.scatterShape), 6));
        }

        m_curves.append(curve);
        curveCount++;
    }

    updateTableStructure();

    m_plot->xAxis->setLabel(m_commonHeaders[xIndex]);
    m_plot->yAxis->setLabel(m_commonHeaders[yIndex]);
    m_plot->legend->setVisible(true);

    m_plot->rescaleAxes();
    m_plot->replot();
}

double MainWindow::interpolateY(double x, const QVector<double>& xData, const QVector<double>& yData)
{
    if (xData.isEmpty() || yData.isEmpty()) {
        return qQNaN();
    }

    if (xData.size() != yData.size()) {
        return qQNaN();
    }

    if (x <= xData.first()) {
        return yData.first();
    }
    if (x >= xData.last()) {
        return yData.last();
    }

    for (int i = 0; i < xData.size() - 1; ++i) {
        if (x >= xData[i] && x <= xData[i + 1]) {
            double t = (x - xData[i]) / (xData[i + 1] - xData[i]);
            return yData[i] + t * (yData[i + 1] - yData[i]);
        }
    }

    return qQNaN();
}

void MainWindow::clearPlot()
{
    for (QCPCurve *curve : m_curves) {
        m_plot->removePlottable(curve);
        delete curve;
    }
    m_curves.clear();
    m_plotData.clear();
    m_cursorDataList.clear();

    for (int i = m_plot->itemCount() - 1; i >= 0; --i) {
        m_plot->removeItem(i);
    }

    int curveCount = m_curves.size();
    int colCount = 1 + curveCount + (curveCount - 1) * 2 + (curveCount > 1 ? 0 : 0);
    m_dataTable->setColumnCount(colCount);

    QStringList headers;
    headers << "X";
    for (int i = 0; i < curveCount; ++i) {
        headers << QString("曲线%1").arg(i + 1);
    }
    for (int i = 1; i < curveCount; ++i) {
        headers << QString("曲线1-曲线%1").arg(i + 1);
        headers << QString("(曲线1-曲线%1)/曲线1").arg(i + 1);
    }
    m_dataTable->setHorizontalHeaderLabels(headers);

    m_dataTable->setRowCount(1);
    for (int j = 0; j < colCount; ++j) {
        m_dataTable->setItem(0, j, new QTableWidgetItem(""));
    }

    m_plot->replot();
}

void MainWindow::clearAll()
{
    clearPlot();

    m_dataFiles.clear();
    m_commonHeaders.clear();
    m_curveSettings.clear();
    m_fileListWidget->clear();
    m_xAxisComboBox->clear();
    m_yAxisComboBox->clear();
    m_dataTable->clear();
    m_dataTable->setRowCount(0);
    m_dataTable->setColumnCount(0);
}

void MainWindow::updateTableStructure()
{
    int curveCount = m_curves.size();
    int colCount = 1 + curveCount + (curveCount - 1) * 2 + (curveCount > 1 ? 0 : 0);
    m_dataTable->setColumnCount(colCount);

    QStringList headers;
    headers << "X";
    for (int i = 0; i < curveCount; ++i) {
        headers << QString("曲线%1").arg(i + 1);
    }
    for (int i = 1; i < curveCount; ++i) {
        headers << QString("曲线1-曲线%1").arg(i + 1);
        headers << QString("(曲线1-曲线%1)/曲线1").arg(i + 1);
    }
    m_dataTable->setHorizontalHeaderLabels(headers);

    int currentRows = m_dataTable->rowCount();
    int requiredRows = m_cursorDataList.size();
    if (requiredRows > currentRows) {
        m_dataTable->setRowCount(requiredRows);
        for (int row = currentRows; row < requiredRows; ++row) {
            for (int col = 0; col < colCount; ++col) {
                m_dataTable->setItem(row, col, new QTableWidgetItem(""));
            }
        }
    } else if (requiredRows < currentRows) {
        m_dataTable->setRowCount(requiredRows);
    }
}

void MainWindow::fillTableData()
{
    int curveCount = m_curves.size();
    
    m_dataTable->setRowCount(m_cursorDataList.size());
    
    for (int row = 0; row < m_cursorDataList.size(); ++row) {
        const CursorData& cd = m_cursorDataList[row];
        
        m_dataTable->setItem(row, 0, new QTableWidgetItem(QString::number(cd.x, 'g', 10)));
        
        for (int i = 0; i < cd.yValues.size() && i < curveCount; ++i) {
            double y = cd.yValues[i];
            if (!qIsNaN(y)) {
                m_dataTable->setItem(row, i + 1, new QTableWidgetItem(QString::number(y, 'g', 10)));
            } else {
                m_dataTable->setItem(row, i + 1, new QTableWidgetItem("N/A"));
            }
        }
        
        if (curveCount > 1) {
            for (int i = 1; i < cd.yValues.size() && i < curveCount; ++i) {
                double diff = cd.yValues[0] - cd.yValues[i];
                double percent = (cd.yValues[0] != 0) ? (diff / cd.yValues[0]) * 100 : 0;
                
                m_dataTable->setItem(row, curveCount + (i - 1) * 2 + 1, new QTableWidgetItem(QString::number(diff, 'g', 10)));
                m_dataTable->setItem(row, curveCount + (i - 1) * 2 + 2, new QTableWidgetItem(QString::number(percent, 'g', 6) + "%"));
            }
        }
    }
}

void MainWindow::addCursorLine(double x, const QVector<double>& yValues)
{
    QCPItemLine *verticalLine = new QCPItemLine(m_plot);
    verticalLine->start->setCoords(x, m_plot->yAxis->range().lower);
    verticalLine->end->setCoords(x, m_plot->yAxis->range().upper);
    verticalLine->setPen(QPen(Qt::red, 1, Qt::DashLine));
    verticalLine->setSelectable(false);

    m_plot->replot();
}

void MainWindow::updateTableWithCursorData(double x, const QVector<double>& yValues)
{
    int curveCount = yValues.size();
    int colCount = 1 + curveCount + (curveCount - 1) * 2 + (curveCount > 1 ? 0 : 0);

    if (m_dataTable->columnCount() != colCount) {
        m_dataTable->setColumnCount(colCount);
        QStringList headers;
        headers << "X";
        for (int i = 0; i < curveCount; ++i) {
            headers << QString("曲线%1").arg(i + 1);
        }
        for (int i = 1; i < curveCount; ++i) {
            headers << QString("曲线1-曲线%1").arg(i + 1);
            headers << QString("(曲线1-曲线%1)/曲线1").arg(i + 1);
        }
        m_dataTable->setHorizontalHeaderLabels(headers);
    }

    int rowIndex = m_cursorDataList.size() - 1;
    m_dataTable->setRowCount(m_cursorDataList.size());

    m_dataTable->setItem(rowIndex, 0, new QTableWidgetItem(QString::number(x, 'g', 10)));

    for (int i = 0; i < curveCount; ++i) {
        double y = yValues[i];
        if (!qIsNaN(y)) {
            m_dataTable->setItem(rowIndex, i + 1, new QTableWidgetItem(QString::number(y, 'g', 10)));
        } else {
            m_dataTable->setItem(rowIndex, i + 1, new QTableWidgetItem("N/A"));
        }
    }

    for (int i = 1; i < curveCount; ++i) {
        double y1 = yValues[0];
        double yi = yValues[i];
        if (!qIsNaN(y1) && !qIsNaN(yi)) {
            double diff = y1 - yi;
            m_dataTable->setItem(rowIndex, curveCount + (i-1)*2 + 1, new QTableWidgetItem(QString::number(diff, 'g', 10)));
            
            if (y1 != 0) {
                double ratio = diff / y1;
                m_dataTable->setItem(rowIndex, curveCount + (i-1)*2 + 2, new QTableWidgetItem(QString::number(ratio, 'f', 6)));
            } else {
                m_dataTable->setItem(rowIndex, curveCount + (i-1)*2 + 2, new QTableWidgetItem("N/A"));
            }
        } else {
            m_dataTable->setItem(rowIndex, curveCount + (i-1)*2 + 1, new QTableWidgetItem("N/A"));
            m_dataTable->setItem(rowIndex, curveCount + (i-1)*2 + 2, new QTableWidgetItem("N/A"));
        }
    }

    m_dataTable->resizeRowsToContents();
}

void MainWindow::onAddFilesClicked()
{
    if (!m_dataFiles.isEmpty()) {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this,
            QString::fromUtf8("确认清除"),
            QString::fromUtf8("添加新文件将清除当前所有数据，确定要继续吗？"),
            QMessageBox::Yes | QMessageBox::No
        );

        if (reply == QMessageBox::Yes) {
            clearAll();
        } else {
            return;
        }
    }

    QStringList files = QFileDialog::getOpenFileNames(
        this,
        QString::fromUtf8("选择数据文件"),
        QDir::homePath(),
        QString::fromUtf8("CSV文件 (*.csv);;所有文件 (*.*)")
    );

    if (files.isEmpty()) {
        return;
    }

    QVector<DataFile> newFiles;

    for (const QString& filePath : files) {
        QFileInfo fileInfo(filePath);
        QString ext = fileInfo.suffix().toLower();

        DataFile dataFile;
        dataFile.filePath = filePath;
        dataFile.fileName = fileInfo.completeBaseName();

        bool success = false;
        if (ext == "csv") {
            success = readCsvFile(filePath, dataFile);
        }

        if (!success) {
            QMessageBox::warning(this, QString::fromUtf8("错误"),
                QString::fromUtf8("无法读取文件: %1").arg(fileInfo.fileName()));
            continue;
        }

        newFiles.append(dataFile);
    }

    if (newFiles.isEmpty()) {
        return;
    }

    QVector<DataFile> allFiles = m_dataFiles;
    for (const DataFile& f : newFiles) {
        allFiles.append(f);
    }

    if (!validateHeaders(allFiles)) {
        QMessageBox::warning(this, QString::fromUtf8("错误"),
            QString::fromUtf8("文件表头不一致，无法添加！\n所有文件的列名必须完全相同。"));
        return;
    }

    for (const DataFile& dataFile : newFiles) {
        DataFile file = dataFile;
        file.curveIndex = m_dataFiles.size();
        m_dataFiles.append(file);
    }

    m_commonHeaders = m_dataFiles[0].headers;

    QVector<QColor> defaultColors;
    defaultColors << QColor("#FF6B6B") << QColor("#4ECDC4") << QColor("#45B7D1") << QColor("#96CEB4")
                  << QColor("#9B59B6") << QColor("#F39C12");

    for (int i = 0; i < m_dataFiles.size(); ++i) {
        QListWidgetItem *item = new QListWidgetItem(m_fileListWidget);
        item->setData(Qt::UserRole, i);

        CurveSettings settings;
        settings.color = defaultColors[i % defaultColors.size()];
        settings.lineWidth = 2;
        settings.scatterEnabled = false;
        settings.scatterShape = static_cast<int>(QCPScatterStyle::ssCircle);
        m_curveSettings.append(settings);

        QString displayText = QString::fromUtf8("曲线%1: %2").arg(i + 1).arg(m_dataFiles[i].fileName);
        QCheckBox *checkBox = new QCheckBox(displayText);
        checkBox->setChecked(true);
        m_fileListWidget->setItemWidget(item, checkBox);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
    }

    updateColumnComboBoxes();
}

void MainWindow::onPlotButtonClicked()
{
    plotData();
}

void MainWindow::onFileSelectionChanged()
{
}

void MainWindow::onCurveSettingsChanged()
{
    // 更新所有曲线的设置
    for (int i = 0; i < m_curveSettings.size(); ++i) {
        CurveSettings &settings = m_curveSettings[i];
        // 从UI控件获取设置值
        settings.lineWidth = m_lineWidthSpinBox->value();
        settings.scatterEnabled = m_showScatterCheckBox->isChecked();
        settings.scatterShape = m_scatterShapeComboBox->currentData().toInt();
    }
    applyCurveSettings();
}

void MainWindow::applyCurveSettings()
{
    for (int i = 0; i < m_curves.size() && i < m_curveSettings.size(); ++i) {
        QCPCurve *curve = m_curves[i];
        CurveSettings &settings = m_curveSettings[i];

        curve->setPen(QPen(settings.color, settings.lineWidth));

        if (settings.scatterEnabled) {
            curve->setScatterStyle(QCPScatterStyle(static_cast<QCPScatterStyle::ScatterShape>(settings.scatterShape), 6));
        } else {
            curve->setScatterStyle(QCPScatterStyle::ssNone);
        }
    }

    m_plot->replot();
}

void MainWindow::onMousePress(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        double x = m_plot->xAxis->pixelToCoord(event->pos().x());

        QVector<double> yValues;

        int xIndex = m_xAxisComboBox->currentIndex();
        int yIndex = m_yAxisComboBox->currentIndex();

        QList<QListWidgetItem*> selectedItems;
        for (int i = 0; i < m_fileListWidget->count(); ++i) {
            QListWidgetItem *item = m_fileListWidget->item(i);
            QWidget *widget = m_fileListWidget->itemWidget(item);
            if (QCheckBox *checkBox = qobject_cast<QCheckBox*>(widget)) {
                if (checkBox->isChecked()) {
                    selectedItems.append(item);
                }
            }
        }

        for (QListWidgetItem *item : selectedItems) {
            int fileIndex = item->data(Qt::UserRole).toInt();
            if (fileIndex < 0 || fileIndex >= m_dataFiles.size()) continue;

            DataFile &file = m_dataFiles[fileIndex];

            if (xIndex >= file.dataColumns.size() || yIndex >= file.dataColumns.size()) continue;
            if (!file.isNumericColumn[xIndex] || !file.isNumericColumn[yIndex]) continue;

            double interpolatedY = interpolateY(x, file.dataColumns[xIndex], file.dataColumns[yIndex]);
            yValues.append(interpolatedY);
        }

        addCursorLine(x, yValues);
        m_cursorDataList.append({x, yValues});
        updateTableWithCursorData(x, yValues);
    }
}

void MainWindow::onNewProject()
{
    if (!m_dataFiles.isEmpty()) {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this,
            QString::fromUtf8("确认新建"),
            QString::fromUtf8("新建工程将清除当前所有数据，确定要继续吗？"),
            QMessageBox::Yes | QMessageBox::No
        );

        if (reply == QMessageBox::Yes) {
            clearAll();
            m_currentProjectPath.clear();
            setWindowTitle(QString::fromUtf8("Excel/CSV数据绘图工具 - 新建工程"));
        }
    }
}

void MainWindow::onSaveProject()
{
    QString filePath;
    if (m_currentProjectPath.isEmpty()) {
        filePath = QFileDialog::getSaveFileName(
            this,
            QString::fromUtf8("保存工程"),
            QDir::homePath(),
            QString::fromUtf8("工程文件 (*.edp)")
        );
        if (filePath.isEmpty()) {
            return;
        }
        if (!filePath.endsWith(".edp")) {
            filePath += ".edp";
        }
    } else {
        filePath = m_currentProjectPath;
    }

    if (saveProject(filePath)) {
        m_currentProjectPath = filePath;
        setWindowTitle(QString::fromUtf8("Excel/CSV数据绘图工具 - %1").arg(QFileInfo(filePath).baseName()));
        QMessageBox::information(this, QString::fromUtf8("保存成功"), QString::fromUtf8("工程已保存到: %1").arg(filePath));
    } else {
        QMessageBox::warning(this, QString::fromUtf8("保存失败"), QString::fromUtf8("无法保存工程文件"));
    }
}

void MainWindow::onLoadProject()
{
    if (!m_dataFiles.isEmpty()) {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this,
            QString::fromUtf8("确认加载"),
            QString::fromUtf8("加载工程将清除当前所有数据，确定要继续吗？"),
            QMessageBox::Yes | QMessageBox::No
        );

        if (reply == QMessageBox::Yes) {
            clearAll();
        } else {
            return;
        }
    }

    QString filePath = QFileDialog::getOpenFileName(
        this,
        QString::fromUtf8("打开工程"),
        QDir::homePath(),
        QString::fromUtf8("工程文件 (*.edp)")
    );

    if (filePath.isEmpty()) {
        return;
    }

    if (loadProject(filePath)) {
        m_currentProjectPath = filePath;
        setWindowTitle(QString::fromUtf8("Excel/CSV数据绘图工具 - %1").arg(QFileInfo(filePath).baseName()));
    } else {
        QMessageBox::warning(this, QString::fromUtf8("加载失败"), QString::fromUtf8("无法加载工程文件"));
    }
}

bool MainWindow::saveProject(const QString& filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }

    QJsonObject root;
    root["version"] = "1.0";
    root["appName"] = "ExcelDataPlotter";

    QJsonArray filesArray;
    for (const DataFile& df : m_dataFiles) {
        QJsonObject fileObj;
        fileObj["filePath"] = df.filePath;
        fileObj["fileName"] = df.fileName;
        filesArray.append(fileObj);
    }
    root["files"] = filesArray;

    root["xAxisIndex"] = m_xAxisComboBox->currentIndex();
    root["yAxisIndex"] = m_yAxisComboBox->currentIndex();

    QJsonArray curveSettingsArray;
    for (const CurveSettings& cs : m_curveSettings) {
        QJsonObject csObj;
        csObj["color"] = cs.color.name();
        csObj["scatterEnabled"] = cs.scatterEnabled;
        csObj["scatterShape"] = cs.scatterShape;
        csObj["lineWidth"] = cs.lineWidth;
        curveSettingsArray.append(csObj);
    }
    root["curveSettings"] = curveSettingsArray;

    root["xAxisRange"] = m_plot->xAxis->range().lower;
    root["yAxisRange"] = m_plot->yAxis->range().lower;
    root["xAxisRangeUpper"] = m_plot->xAxis->range().upper;
    root["yAxisRangeUpper"] = m_plot->yAxis->range().upper;

    QJsonArray cursorDataArray;
    for (const CursorData& cd : m_cursorDataList) {
        QJsonObject cdObj;
        cdObj["x"] = cd.x;
        QJsonArray yArray;
        for (double y : cd.yValues) {
            yArray.append(y);
        }
        cdObj["yValues"] = yArray;
        cursorDataArray.append(cdObj);
    }
    root["cursorData"] = cursorDataArray;

    QJsonDocument doc(root);
    file.write(doc.toJson());
    file.close();

    return true;
}

bool MainWindow::loadProject(const QString& filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, QString::fromUtf8("加载失败"),
            QString::fromUtf8("无法打开工程文件: %1").arg(filePath));
        return false;
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull() || !doc.isObject()) {
        QMessageBox::warning(this, QString::fromUtf8("加载失败"),
            QString::fromUtf8("工程文件格式无效: %1").arg(filePath));
        return false;
    }

    QJsonObject root = doc.object();

    if (root["appName"].toString() != "ExcelDataPlotter") {
        QMessageBox::warning(this, QString::fromUtf8("加载失败"),
            QString::fromUtf8("无效的工程文件格式"));
        return false;
    }

    clearAll();

    QJsonArray filesArray = root["files"].toArray();
    QStringList filePaths;
    QStringList missingFiles;

    for (const QJsonValue& val : filesArray) {
        QJsonObject fileObj = val.toObject();
        QString filePathItem = fileObj["filePath"].toString();
        QString fileNameItem = fileObj["fileName"].toString();

        if (filePathItem.isEmpty()) {
            continue;
        }

        DataFile dataFile;
        dataFile.filePath = filePathItem;
        dataFile.fileName = fileNameItem;

        QFileInfo fi(filePathItem);
        QString ext = fi.suffix().toLower();
        bool success = false;

        if (ext == "csv") {
            if (fi.exists()) {
                success = readCsvFile(filePathItem, dataFile);
            } else {
                missingFiles.append(filePathItem);
            }
        }

        if (success) {
            dataFile.curveIndex = m_dataFiles.size();
            m_dataFiles.append(dataFile);
            filePaths.append(filePathItem);
        }
    }

    if (!missingFiles.isEmpty()) {
        QMessageBox::warning(this, QString::fromUtf8("部分文件丢失"),
            QString::fromUtf8("以下文件无法找到:\n%1\n\n工程加载可能不完整。").arg(missingFiles.join("\n")));
    }

    if (m_dataFiles.isEmpty()) {
        QMessageBox::warning(this, QString::fromUtf8("加载失败"),
            QString::fromUtf8("没有成功加载任何数据文件"));
        return false;
    }

    m_commonHeaders = m_dataFiles[0].headers;

    QVector<QColor> defaultColors;
    defaultColors << QColor("#FF6B6B") << QColor("#4ECDC4") << QColor("#45B7D1") << QColor("#96CEB4")
                  << QColor("#9B59B6") << QColor("#F39C12");

    m_curveSettings.clear();
    QJsonArray curveSettingsArray = root["curveSettings"].toArray();
    for (const QJsonValue& val : curveSettingsArray) {
        QJsonObject csObj = val.toObject();
        CurveSettings cs;
        cs.color = QColor(csObj["color"].toString("#FF6B6B"));
        cs.scatterEnabled = csObj["scatterEnabled"].toBool(false);
        cs.scatterShape = csObj["scatterShape"].toInt(QCPScatterStyle::ssCircle);
        cs.lineWidth = csObj["lineWidth"].toInt(2);
        m_curveSettings.append(cs);
    }

    while (m_curveSettings.size() < m_dataFiles.size()) {
        CurveSettings cs;
        cs.color = defaultColors[m_curveSettings.size() % defaultColors.size()];
        cs.scatterEnabled = false;
        cs.scatterShape = QCPScatterStyle::ssCircle;
        cs.lineWidth = 2;
        m_curveSettings.append(cs);
    }

    updateColumnComboBoxes();
    updateFileListWidget();

    int xIndex = root["xAxisIndex"].toInt(0);
    int yIndex = root["yAxisIndex"].toInt(1);
    if (xIndex >= 0 && xIndex < m_xAxisComboBox->count()) {
        m_xAxisComboBox->setCurrentIndex(xIndex);
    }
    if (yIndex >= 0 && yIndex < m_yAxisComboBox->count()) {
        m_yAxisComboBox->setCurrentIndex(yIndex);
    }

    for (int i = 0; i < m_fileListWidget->count() && i < m_dataFiles.size(); ++i) {
        QListWidgetItem *item = m_fileListWidget->item(i);
        QWidget *widget = m_fileListWidget->itemWidget(item);
        if (QCheckBox *checkBox = qobject_cast<QCheckBox*>(widget)) {
            checkBox->setChecked(true);
        }
    }

    plotData();

    double xLower = root["xAxisRange"].toDouble();
    double xUpper = root["xAxisRangeUpper"].toDouble();
    double yLower = root["yAxisRange"].toDouble();
    double yUpper = root["yAxisRangeUpper"].toDouble();

    if (xLower != 0 || xUpper != 0) {
        m_plot->xAxis->setRange(xLower, xUpper);
        m_plot->yAxis->setRange(yLower, yUpper);
        m_plot->replot();
    }

    QJsonArray cursorDataArray = root["cursorData"].toArray();
    for (const QJsonValue& val : cursorDataArray) {
        QJsonObject cdObj = val.toObject();
        double x = cdObj["x"].toDouble();
        QJsonArray yArray = cdObj["yValues"].toArray();
        QVector<double> yValues;
        for (const QJsonValue& yVal : yArray) {
            yValues.append(yVal.toDouble());
        }
        m_cursorDataList.append({x, yValues});
        addCursorLine(x, yValues);
    }
    updateTableStructure();
    fillTableData();

    return true;
}
