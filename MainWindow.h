#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class QTableWidget;
class QLabel;
class QLineEdit;
class QComboBox;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void openDonorForm();
    void openRecipientForm();
    void runMatching();
    void refreshDashboard();
    void refreshReports();
    void exportReportsCsv();
    void editSelectedFood();
    void deleteSelectedFood();

private:
    QLabel *availableLabel = nullptr;
    QLabel *expiringLabel = nullptr;
    QLabel *expiredLabel = nullptr;
    QLabel *distributedLabel = nullptr;
    QLabel *expiryAlertLabel = nullptr;

    QLabel *totalDonationsReportLabel = nullptr;
    QLabel *availableItemsReportLabel = nullptr;
    QLabel *remainingUnitsReportLabel = nullptr;
    QLabel *distributedUnitsReportLabel = nullptr;
    QLabel *expiredItemsReportLabel = nullptr;
    QLabel *pendingUnitsReportLabel = nullptr;

    QTableWidget *foodTable = nullptr;
    QTableWidget *recipientTable = nullptr;
    QTableWidget *distributionTable = nullptr;
    QTableWidget *reportTable = nullptr;

    QLineEdit *inventorySearch = nullptr;
    QComboBox *statusFilter = nullptr;
    QComboBox *categoryFilter = nullptr;
};

#endif // MAINWINDOW_H
