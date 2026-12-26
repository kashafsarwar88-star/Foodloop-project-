#include "MainWindow.h"
#include "FoodLoopData.h"
#include "FoodLogic.h"
#include "FileManager.h"
#include "DonorForm.h"
#include "RecipientForm.h"

#include <QWidget>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QHeaderView>
#include <QMessageBox>
#include <QDate>
#include <QStringList>
#include <QTableWidgetItem>
#include <QAbstractItemView>
#include <QBrush>
#include <QColor>\n#include <QFont>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QLineEdit>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QSpinBox>
#include <QDateEdit>
#include <QSignalBlocker>
#include <QSet>

static QWidget *makeCard(const QString &heading, QLabel **valueLabel)
{
    QWidget *card = new QWidget;
    card->setObjectName("metricCard");
    card->setMinimumHeight(105);
    card->setStyleSheet(
        "QWidget#metricCard { background: #ffffff; border: 1px solid #dce9de; "
        "border-left: 5px solid #2f8f4e; border-radius: 12px; }"
        );

    QVBoxLayout *layout = new QVBoxLayout(card);
    QLabel *title = new QLabel(heading);
    title->setStyleSheet("border: none; color: #617568; font-size: 12px; "
                         "font-weight: 600; padding: 2px 4px;");

    *valueLabel = new QLabel("0");
    (*valueLabel)->setStyleSheet(
        "border: none; color: #174d2b; font-size: 27px; font-weight: 800; padding: 2px 4px;"
        );

    layout->addWidget(title);
    layout->addWidget(*valueLabel);
    return card;
}

static QTableWidgetItem *createCell(const QString &value)
{
    QTableWidgetItem *item = new QTableWidgetItem(value);
    item->setForeground(QBrush(QColor("#222222")));
    item->setBackground(QBrush(QColor("#ffffff")));
    item->setTextAlignment(Qt::AlignCenter);
    return item;
}

static QString donorNameForFoodId(int foodId)
{
    for (int i = 0; i < foodCount; ++i) {
        if (foodList[i].id == foodId)
            return foodList[i].donorName;
    }
    return "Donation record retained in history";
}

static int remainingInventoryUnits()
{
    int total = 0;
    for (int i = 0; i < foodCount; ++i) {
        if (foodList[i].quantity > 0)
            total += foodList[i].quantity;
    }
    return total;
}

static int expiredFoodItemCount()
{
    int count = 0;
    const QDate today = QDate::currentDate();

    for (int i = 0; i < foodCount; ++i) {
        if (foodList[i].quantity > 0 &&
            foodList[i].expiryDate.isValid() &&
            foodList[i].expiryDate < today) {
            ++count;
        }
    }
    return count;
}

static int expiringTodayCount()
{
    int count = 0;
    const QDate today = QDate::currentDate();
    for (int i = 0; i < foodCount; ++i) {
        if (foodList[i].quantity > 0 && foodList[i].expiryDate.isValid() &&
            foodList[i].expiryDate == today)
            ++count;
    }
    return count;
}

static int expiringWithinThreeDaysCount()
{
    int count = 0;
    const QDate today = QDate::currentDate();
    for (int i = 0; i < foodCount; ++i) {
        const QDate expiry = foodList[i].expiryDate;
        if (foodList[i].quantity > 0 && expiry.isValid() &&
            expiry > today && today.daysTo(expiry) <= 3)
            ++count;
    }
    return count;
}

static int pendingRequestUnits()
{
    int total = 0;
    for (int i = 0; i < recipientCount; ++i) {
        if (recipientList[i].remainingQuantity > 0)
            total += recipientList[i].remainingQuantity;
    }
    return total;
}

static QString foodStatus(const FoodItem &food)
{
    if (food.quantity <= 0)
        return "Distributed";

    if (!food.expiryDate.isValid())
        return "Date Not Set";

    const QDate today = QDate::currentDate();
    if (food.expiryDate < today)
        return "Expired";
    if (food.expiryDate == today)
        return "Expires Today";
    if (today.daysTo(food.expiryDate) <= 3)
        return "Expiring Soon";

    return "Available";
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("FoodLoop - Food Waste Redistribution System");
    resize(1200, 800);

    setStyleSheet(
        "QMainWindow { background-color: #f3f7f3; }"
        "QPushButton { background-color: #287a3b; color: white; padding: 10px 15px; "
        "border: none; border-radius: 7px; font-weight: 700; }"
        "QPushButton:hover { background-color: #1f6030; }"
        "QPushButton:pressed { background-color: #174d2b; }"
        "QTabWidget::pane { background-color: #ffffff; border: 1px solid #dce7dd; "
        "border-radius: 8px; top: -1px; }"
        "QTabBar::tab { background-color: #e8f0e9; color: #365442; "
        "padding: 12px 20px; margin-right: 3px; border-top-left-radius: 7px; "
        "border-top-right-radius: 7px; font-weight: 600; }"
        "QTabBar::tab:selected { background-color: #287a3b; color: white; }"
        "QLabel { color: #285b38; }"

        // Input controls: readable text on a light background.
        "QLineEdit, QSpinBox, QDateEdit {"
        "background-color: #ffffff;"
        "color: #222222;"
        "padding: 7px;"
        "border: 1px solid #9ab99f;"
        "border-radius: 5px;"
        "}"

        // Combo boxes and their popup lists.
        "QComboBox {"
        "background-color: #ffffff;"
        "color: #222222;"
        "padding: 7px;"
        "border: 1px solid #39834a;"
        "border-radius: 5px;"
        "min-height: 24px;"
        "}"
        "QComboBox:hover { border: 1px solid #287a3b; }"
        "QComboBox::drop-down {"
        "background-color: #e8f2e8;"
        "border-left: 1px solid #9ab99f;"
        "width: 28px;"
        "}"
        "QComboBox QAbstractItemView {"
        "background-color: #ffffff;"
        "color: #222222;"
        "selection-background-color: #287a3b;"
        "selection-color: #ffffff;"
        "border: 1px solid #39834a;"
        "outline: none;"
        "padding: 4px;"
        "}"
        "QComboBox QAbstractItemView::item {"
        "background-color: #ffffff;"
        "color: #222222;"
        "min-height: 30px;"
        "padding: 5px;"
        "}"
        "QComboBox QAbstractItemView::item:hover {"
        "background-color: #e1f0e3;"
        "color: #222222;"
        "}"
        "QComboBox QAbstractItemView::item:selected {"
        "background-color: #287a3b;"
        "color: #ffffff;"
        "}"
        );

    if (!loadAllData()) {
        QMessageBox::warning(
            this,
            "Data Warning",
            "Saved data could not be read. Please check foodloop_data.txt."
            );
    }

    QTabWidget *tabs = new QTabWidget(this);
    setCentralWidget(tabs);

    // DASHBOARD AND FOOD INVENTORY PAGE
    QWidget *dashboardPage = new QWidget;
    QVBoxLayout *dashboardLayout = new QVBoxLayout(dashboardPage);
    dashboardLayout->setContentsMargins(22, 20, 22, 20);
    dashboardLayout->setSpacing(14);

    // Welcome / hero section
    QWidget *hero = new QWidget;
    hero->setObjectName("dashboardHero");
    hero->setStyleSheet(
        "QWidget#dashboardHero { background: #e4f2e6; border: 1px solid #d0e6d3; "
        "border-radius: 14px; }"
        );
    QVBoxLayout *heroLayout = new QVBoxLayout(hero);
    heroLayout->setContentsMargins(20, 15, 20, 15);
    QLabel *heroTitle = new QLabel("Welcome to FoodLoop");
    heroTitle->setStyleSheet("font-size: 25px; font-weight: 800; color: #174d2b;");
    QLabel *heroSubtitle = new QLabel(
        "Reduce food waste. Connect surplus food with people who need it."
        );
    heroSubtitle->setStyleSheet("font-size: 13px; color: #52705a;");
    heroLayout->addWidget(heroTitle);
    heroLayout->addWidget(heroSubtitle);
    dashboardLayout->addWidget(hero);

    // Live expiry alert panel
    QWidget *alertPanel = new QWidget;
    alertPanel->setObjectName("expiryAlertPanel");
    alertPanel->setStyleSheet(
        "QWidget#expiryAlertPanel { background: #fff8e8; border: 1px solid #f0d79a; "
        "border-radius: 10px; }"
        );
    QHBoxLayout *alertLayout = new QHBoxLayout(alertPanel);
    alertLayout->setContentsMargins(14, 9, 14, 9);
    expiryAlertLabel = new QLabel("Expiry monitoring is active.");
    expiryAlertLabel->setWordWrap(true);
    expiryAlertLabel->setStyleSheet("color: #765316; font-weight: 600;");
    QPushButton *urgentButton = new QPushButton("Show Urgent Items");
    urgentButton->setStyleSheet(
        "QPushButton { background: #b7791f; color: white; padding: 8px 13px; }"
        "QPushButton:hover { background: #946116; }"
        );
    alertLayout->addWidget(expiryAlertLabel, 1);
    alertLayout->addWidget(urgentButton);
    dashboardLayout->addWidget(alertPanel);

    // KPI cards
    QHBoxLayout *cards = new QHBoxLayout;
    cards->setSpacing(12);
    cards->addWidget(makeCard("AVAILABLE FOOD ITEMS", &availableLabel));
    cards->addWidget(makeCard("EXPIRING SOON", &expiringLabel));
    cards->addWidget(makeCard("EXPIRED ITEMS", &expiredLabel));
    cards->addWidget(makeCard("DISTRIBUTED UNITS", &distributedLabel));
    dashboardLayout->addLayout(cards);

    QLabel *foodTitle = new QLabel("Food Inventory");
    foodTitle->setStyleSheet(
        "font-size: 20px; font-weight: 800; color: #174d2b; padding-top: 5px;"
        );
    dashboardLayout->addWidget(foodTitle);

    QLabel *inventoryHint = new QLabel(
        "Search, filter, review expiry status, and manage registered donations."
        );
    inventoryHint->setStyleSheet("color: #718176; font-size: 12px;");
    dashboardLayout->addWidget(inventoryHint);

    // Search and filter controls
    QHBoxLayout *filterLayout = new QHBoxLayout;
    filterLayout->setSpacing(9);

    inventorySearch = new QLineEdit;
    inventorySearch->setPlaceholderText("Search food, donor, contact, or category...");
    inventorySearch->setMinimumHeight(38);

    statusFilter = new QComboBox;
    statusFilter->addItems({
        "All statuses", "Available", "Expiring Soon", "Expires Today",
        "Expired", "Needs Attention", "Date Not Set", "Distributed"
    });
    statusFilter->setMinimumHeight(38);

    categoryFilter = new QComboBox;
    categoryFilter->addItem("All categories");
    categoryFilter->setMinimumHeight(38);

    statusFilter->setMaxVisibleItems(8);
    categoryFilter->setMaxVisibleItems(8);

    filterLayout->addWidget(new QLabel("Search"));
    filterLayout->addWidget(inventorySearch, 2);
    filterLayout->addWidget(new QLabel("Status"));
    filterLayout->addWidget(statusFilter, 1);
    filterLayout->addWidget(new QLabel("Category"));
    filterLayout->addWidget(categoryFilter, 1);
    dashboardLayout->addLayout(filterLayout);

    foodTable = new QTableWidget;
    foodTable->setColumnCount(6);
    foodTable->setHorizontalHeaderLabels({
        "Food", "Category", "Donor", "Available Qty", "Expiry Date", "Status"
    });
    foodTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    foodTable->verticalHeader()->setDefaultSectionSize(38);
    foodTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    foodTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    foodTable->setSelectionMode(QAbstractItemView::SingleSelection);
    foodTable->setAlternatingRowColors(true);
    foodTable->setShowGrid(false);
    foodTable->setStyleSheet(
        "QTableWidget { background: white; color: #263b2d; gridline-color: #edf2ed; "
        "selection-background-color: #d9efdd; selection-color: #174d2b; font-size: 13px; "
        "border: 1px solid #dce7dd; border-radius: 8px; }"
        "QHeaderView::section { background: #287a3b; color: white; padding: 10px; "
        "font-weight: 700; border: none; }"
        "QTableWidget::item:alternate { background: #f6faf6; }"
        );
    dashboardLayout->addWidget(foodTable, 1);

    QHBoxLayout *actions = new QHBoxLayout;
    actions->setSpacing(8);
    QPushButton *donorButton = new QPushButton("＋  Add Donation");
    QPushButton *recipientButton = new QPushButton("Register Recipient");
    QPushButton *matchButton = new QPushButton("Match Food");
    QPushButton *editFoodButton = new QPushButton("Edit Selected");
    QPushButton *deleteFoodButton = new QPushButton("Delete Selected");
    QPushButton *refreshButton = new QPushButton("Refresh");
    actions->addWidget(donorButton);
    actions->addWidget(recipientButton);
    actions->addWidget(matchButton);
    actions->addStretch();
    actions->addWidget(editFoodButton);
    actions->addWidget(deleteFoodButton);
    actions->addWidget(refreshButton);
    dashboardLayout->addLayout(actions);

    // RECIPIENTS PAGE
    QWidget *recipientPage = new QWidget;
    QVBoxLayout *recipientLayout = new QVBoxLayout(recipientPage);

    QLabel *recipientTitle = new QLabel("Registered Recipients");
    recipientTitle->setStyleSheet(
        "font-size: 18px; font-weight: bold; color: #286b38; padding: 8px;"
        );
    recipientLayout->addWidget(recipientTitle);

    recipientTable = new QTableWidget;
    recipientTable->setColumnCount(6);
    recipientTable->setHorizontalHeaderLabels({
        "Name", "Contact", "Address", "Category", "Requested", "Remaining"
    });
    recipientTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    recipientTable->verticalHeader()->setDefaultSectionSize(35);
    recipientTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    recipientTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    recipientTable->setAlternatingRowColors(true);
    recipientTable->setStyleSheet(
        "QTableWidget { background-color: white; color: #222222; gridline-color: #cccccc; selection-background-color: #c8e6c9; selection-color: #222222; font-size: 13px; }"
        "QHeaderView::section { background-color: #287a3b; color: white; padding: 8px; font-weight: bold; border: 1px solid white; }"
        "QTableWidget::item:alternate { background-color: #f1f7f1; }"
        );
    recipientLayout->addWidget(recipientTable);

    // DISTRIBUTION HISTORY PAGE
    QWidget *historyPage = new QWidget;
    QVBoxLayout *historyLayout = new QVBoxLayout(historyPage);

    QLabel *historyTitle = new QLabel("Completed Food Distributions");
    historyTitle->setStyleSheet(
        "font-size: 18px; font-weight: bold; color: #286b38; padding: 8px;"
        );
    historyLayout->addWidget(historyTitle);

    QLabel *historyDescription = new QLabel(
        "A permanent record of food allocations made by the FoodLoop matching system."
        );
    historyDescription->setStyleSheet("color: #555555; padding: 4px 8px;");
    historyLayout->addWidget(historyDescription);

    distributionTable = new QTableWidget;
    distributionTable->setColumnCount(7);
    distributionTable->setHorizontalHeaderLabels({
        "Record #", "Food Item", "Donor", "Recipient",
        "Quantity", "Distribution Date", "Status"
    });
    distributionTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    distributionTable->verticalHeader()->setDefaultSectionSize(35);
    distributionTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    distributionTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    distributionTable->setAlternatingRowColors(true);
    distributionTable->setStyleSheet(
        "QTableWidget { background-color: white; color: #222222; gridline-color: #cccccc; selection-background-color: #c8e6c9; selection-color: #222222; font-size: 13px; }"
        "QHeaderView::section { background-color: #287a3b; color: white; padding: 8px; font-weight: bold; border: 1px solid white; }"
        "QTableWidget::item:alternate { background-color: #f1f7f1; }"
        );
    historyLayout->addWidget(distributionTable);

    // REPORTS AND STATISTICS PAGE
    QWidget *reportsPage = new QWidget;
    QVBoxLayout *reportsLayout = new QVBoxLayout(reportsPage);

    QLabel *reportsTitle = new QLabel("FoodLoop Reports & Statistics");
    reportsTitle->setStyleSheet(
        "font-size: 20px; font-weight: bold; color: #286b38; padding: 8px;"
        );
    reportsLayout->addWidget(reportsTitle);

    QLabel *reportsDescription = new QLabel(
        "Live operational statistics calculated from the current saved FoodLoop records."
        );
    reportsDescription->setStyleSheet("color: #555555; padding: 2px 8px;");
    reportsLayout->addWidget(reportsDescription);

    QGridLayout *reportCards = new QGridLayout;
    reportCards->addWidget(makeCard("Total donation records", &totalDonationsReportLabel), 0, 0);
    reportCards->addWidget(makeCard("Available food items", &availableItemsReportLabel), 0, 1);
    reportCards->addWidget(makeCard("Remaining food units", &remainingUnitsReportLabel), 0, 2);
    reportCards->addWidget(makeCard("Distributed food units", &distributedUnitsReportLabel), 1, 0);
    reportCards->addWidget(makeCard("Expired food items", &expiredItemsReportLabel), 1, 1);
    reportCards->addWidget(makeCard("Pending request units", &pendingUnitsReportLabel), 1, 2);
    reportsLayout->addLayout(reportCards);

    QLabel *summaryTitle = new QLabel("Operational Summary");
    summaryTitle->setStyleSheet(
        "font-size: 17px; font-weight: bold; color: #286b38; padding: 8px;"
        );
    reportsLayout->addWidget(summaryTitle);

    reportTable = new QTableWidget;
    reportTable->setColumnCount(3);
    reportTable->setHorizontalHeaderLabels({"Metric", "Value", "Description"});
    reportTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    reportTable->verticalHeader()->setDefaultSectionSize(32);
    reportTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    reportTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    reportTable->setAlternatingRowColors(true);
    reportTable->setStyleSheet(
        "QTableWidget { background-color: white; color: #222222; gridline-color: #cccccc; selection-background-color: #c8e6c9; selection-color: #222222; font-size: 13px; }"
        "QHeaderView::section { background-color: #287a3b; color: white; padding: 8px; font-weight: bold; border: 1px solid white; }"
        "QTableWidget::item:alternate { background-color: #f1f7f1; }"
        );
    reportsLayout->addWidget(reportTable);

    QHBoxLayout *reportActions = new QHBoxLayout;
    QPushButton *refreshReportsButton = new QPushButton("Refresh Reports");
    QPushButton *exportReportsButton = new QPushButton("Export Reports to CSV");
    reportActions->addWidget(refreshReportsButton);
    reportActions->addWidget(exportReportsButton);
    reportsLayout->addLayout(reportActions);

    // ADD TABS
    tabs->addTab(dashboardPage, "Dashboard & Food Inventory");
    tabs->addTab(recipientPage, "Recipients");
    tabs->addTab(historyPage, "Distribution History");
    tabs->addTab(reportsPage, "Reports");

    // BUTTON AND FILTER CONNECTIONS
    connect(donorButton, &QPushButton::clicked,
            this, &MainWindow::openDonorForm);
    connect(recipientButton, &QPushButton::clicked,
            this, &MainWindow::openRecipientForm);
    connect(matchButton, &QPushButton::clicked,
            this, &MainWindow::runMatching);
    connect(refreshButton, &QPushButton::clicked,
            this, &MainWindow::refreshDashboard);
    connect(urgentButton, &QPushButton::clicked, this, [this]() {
        statusFilter->setCurrentText("Needs Attention");
        inventorySearch->clear();
    });
    connect(editFoodButton, &QPushButton::clicked,
            this, &MainWindow::editSelectedFood);
    connect(deleteFoodButton, &QPushButton::clicked,
            this, &MainWindow::deleteSelectedFood);
    connect(refreshReportsButton, &QPushButton::clicked,
            this, &MainWindow::refreshReports);
    connect(exportReportsButton, &QPushButton::clicked,
            this, &MainWindow::exportReportsCsv);

    connect(inventorySearch, &QLineEdit::textChanged,
            this, &MainWindow::refreshDashboard);
    connect(statusFilter, &QComboBox::currentTextChanged,
            this, &MainWindow::refreshDashboard);
    connect(categoryFilter, &QComboBox::currentTextChanged,
            this, &MainWindow::refreshDashboard);

    refreshDashboard();
}

void MainWindow::openDonorForm()
{
    DonorForm form(this);
    connect(&form, &DonorForm::dataUpdated,
            this, &MainWindow::refreshDashboard);
    form.exec();
    refreshDashboard();
}

void MainWindow::openRecipientForm()
{
    RecipientForm form(this);
    connect(&form, &RecipientForm::dataUpdated,
            this, &MainWindow::refreshDashboard);
    form.exec();
    refreshDashboard();
}

void MainWindow::runMatching()
{
    if (recipientCount == 0) {
        QMessageBox::information(
            this, "Food Matching", "Please register a recipient first."
            );
        return;
    }

    if (foodCount == 0) {
        QMessageBox::information(
            this, "Food Matching", "No food donations are currently available."
            );
        return;
    }

    const QStringList results = matchFoodToRecipients();

    if (!saveAllData()) {
        QMessageBox::warning(
            this, "Save Warning",
            "Matching completed, but saving the updated records failed."
            );
    }

    refreshDashboard();
    QMessageBox::information(
        this, "Food Matching Results", results.join("\n")
        );
}

void MainWindow::editSelectedFood()
{
    const int row = foodTable->currentRow();
    if (row < 0) {
        QMessageBox::information(
            this, "Edit Donation", "Please select a donation from the inventory table first."
            );
        return;
    }

    QTableWidgetItem *idCell = foodTable->item(row, 0);
    if (!idCell) {
        QMessageBox::warning(this, "Edit Donation", "The selected row is invalid.");
        return;
    }

    const int foodId = idCell->data(Qt::UserRole).toInt();
    FoodItem current;
    bool found = false;

    for (int i = 0; i < foodCount; ++i) {
        if (foodList[i].id == foodId) {
            current = foodList[i];
            found = true;
            break;
        }
    }

    if (!found) {
        QMessageBox::warning(this, "Edit Donation", "The donation record no longer exists.");
        refreshDashboard();
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle("Edit Food Donation");
    dialog.setMinimumWidth(400);

    QVBoxLayout *mainLayout = new QVBoxLayout(&dialog);
    QFormLayout *formLayout = new QFormLayout;

    QLineEdit *donorNameEdit = new QLineEdit(current.donorName);
    QLineEdit *donorContactEdit = new QLineEdit(current.donorContact);
    QLineEdit *foodNameEdit = new QLineEdit(current.foodName);
    QLineEdit *categoryEdit = new QLineEdit(current.category);

    QSpinBox *quantityEdit = new QSpinBox;
    quantityEdit->setRange(0, 1000000);
    quantityEdit->setValue(current.quantity);
    quantityEdit->setToolTip("Enter 0 if no units remain available.");

    QDateEdit *expiryEdit = new QDateEdit(current.expiryDate);
    expiryEdit->setCalendarPopup(true);
    expiryEdit->setDisplayFormat("yyyy-MM-dd");

    formLayout->addRow("Donor name:", donorNameEdit);
    formLayout->addRow("Contact number:", donorContactEdit);
    formLayout->addRow("Food name:", foodNameEdit);
    formLayout->addRow("Category:", categoryEdit);
    formLayout->addRow("Remaining quantity:", quantityEdit);
    formLayout->addRow("Expiry date:", expiryEdit);

    mainLayout->addLayout(formLayout);

    QDialogButtonBox *buttons = new QDialogButtonBox(
        QDialogButtonBox::Save | QDialogButtonBox::Cancel
        );
    mainLayout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted,
            &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected,
            &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted)
        return;

    if (donorNameEdit->text().trimmed().isEmpty() ||
        foodNameEdit->text().trimmed().isEmpty() ||
        categoryEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(
            this, "Invalid Details",
            "Donor name, food name and category cannot be empty."
            );
        return;
    }

    FoodItem updated = current;
    updated.donorName = donorNameEdit->text().trimmed();
    updated.donorContact = donorContactEdit->text().trimmed();
    updated.foodName = foodNameEdit->text().trimmed();
    updated.category = categoryEdit->text().trimmed();
    updated.quantity = quantityEdit->value();
    updated.expiryDate = expiryEdit->date();

    if (!updateFoodItem(foodId, updated)) {
        QMessageBox::warning(
            this, "Update Failed",
            "The donation could not be updated. Please check the entered details."
            );
        return;
    }

    if (!saveAllData()) {
        QMessageBox::warning(
            this, "Save Warning",
            "The record was updated in memory, but saving to disk failed. "
            "Check the project data file and folder permissions."
            );
    }

    refreshDashboard();
    QMessageBox::information(
        this, "Donation Updated", "The food donation was updated successfully."
        );
}

void MainWindow::deleteSelectedFood()
{
    const int row = foodTable->currentRow();
    if (row < 0) {
        QMessageBox::information(
            this, "Delete Donation", "Please select a donation from the inventory table first."
            );
        return;
    }

    QTableWidgetItem *idCell = foodTable->item(row, 0);
    if (!idCell) {
        QMessageBox::warning(this, "Delete Donation", "The selected row is invalid.");
        return;
    }

    const int foodId = idCell->data(Qt::UserRole).toInt();
    const QString foodName = idCell->text();

    const QMessageBox::StandardButton answer = QMessageBox::question(
        this,
        "Confirm Deletion",
        "Are you sure you want to delete the donation \"" + foodName + "\"?\n\n"
                                                                       "Records with completed distribution history cannot be deleted.",
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
        );

    if (answer != QMessageBox::Yes)
        return;

    QString reason;
    if (!deleteFoodItem(foodId, &reason)) {
        QMessageBox::warning(this, "Cannot Delete Donation", reason);
        return;
    }

    if (!saveAllData()) {
        QMessageBox::warning(
            this, "Save Warning",
            "The record was deleted in memory, but saving the change failed. "
            "Check the project data file and folder permissions."
            );
    }

    refreshDashboard();
    QMessageBox::information(
        this, "Donation Deleted", "The selected donation was deleted."
        );
}

void MainWindow::refreshDashboard()
{
    sortFoodByExpiry();

    availableLabel->setText(
        QString::number(availableFoodCount()) + " items"
        );
    expiringLabel->setText(
        QString::number(expiringTodayCount() + expiringWithinThreeDaysCount()) + " items"
        );
    expiredLabel->setText(QString::number(expiredFoodItemCount()) + " items");
    const int expiredNow = expiredFoodItemCount();
    const int todayNow = expiringTodayCount();
    const int upcomingNow = expiringWithinThreeDaysCount();
    expiryAlertLabel->setText(
        QString("%1 expired • %2 expire today • %3 expire within 3 days. "
                "Please prioritize these donations.")
            .arg(expiredNow).arg(todayNow).arg(upcomingNow)
        );
    expiryAlertLabel->setStyleSheet(
        expiredNow > 0
            ? "color: #9b2c2c; font-weight: 700;"
            : "color: #765316; font-weight: 600;"
        );
    distributedLabel->setText(
        QString::number(distributedUnitsCount()) + " units"
        );

    // Rebuild category choices while preserving the user's current selection.
    const QString previousCategory = categoryFilter->currentText();
    {
        QSignalBlocker blocker(categoryFilter);
        categoryFilter->clear();
        categoryFilter->addItem("All categories");

        QSet<QString> categories;
        for (int i = 0; i < foodCount; ++i) {
            const QString category = foodList[i].category.trimmed();
            if (!category.isEmpty())
                categories.insert(category);
        }

        QStringList sortedCategories = categories.values();
        sortedCategories.sort(Qt::CaseInsensitive);
        categoryFilter->addItems(sortedCategories);

        const int previousIndex = categoryFilter->findText(
            previousCategory, Qt::MatchFixedString
            );
        categoryFilter->setCurrentIndex(previousIndex >= 0 ? previousIndex : 0);
    }

    // Populate the inventory table and retain the stable food ID in each row.
    foodTable->clearContents();
    foodTable->setRowCount(foodCount);

    const QString searchText = inventorySearch->text().trimmed();
    const QString selectedStatus = statusFilter->currentText();
    const QString selectedCategory = categoryFilter->currentText();

    for (int i = 0; i < foodCount; ++i) {
        const FoodItem &food = foodList[i];
        const QString status = foodStatus(food);

        QTableWidgetItem *foodCell = createCell(food.foodName);
        foodCell->setData(Qt::UserRole, food.id);

        foodTable->setItem(i, 0, foodCell);
        foodTable->setItem(i, 1, createCell(food.category));
        foodTable->setItem(i, 2, createCell(food.donorName));
        foodTable->setItem(i, 3, createCell(QString::number(food.quantity)));
        foodTable->setItem(
            i, 4, createCell(food.expiryDate.toString("yyyy-MM-dd"))
            );
        QTableWidgetItem *statusCell = createCell(status);
        if (status == "Expired")
            statusCell->setForeground(QBrush(QColor("#b42318")));
        else if (status == "Expires Today")
            statusCell->setForeground(QBrush(QColor("#c05621")));
        else if (status == "Expiring Soon")
            statusCell->setForeground(QBrush(QColor("#a16207")));
        else if (status == "Available")
            statusCell->setForeground(QBrush(QColor("#287a3b")));
        statusCell->setFont(QFont("Segoe UI", 9, QFont::DemiBold));
        foodTable->setItem(i, 5, statusCell);

        const QString searchableText =
            food.foodName + " " + food.donorName + " " +
            food.category + " " + food.donorContact;

        const bool matchesSearch =
            searchText.isEmpty() ||
            searchableText.contains(searchText, Qt::CaseInsensitive);

        const bool matchesStatus =
            selectedStatus == "All statuses" ||
            status == selectedStatus ||
            (selectedStatus == "Needs Attention" &&
             (status == "Expired" || status == "Expires Today" ||
              status == "Expiring Soon"));

        const bool matchesCategory =
            selectedCategory == "All categories" ||
            food.category.compare(selectedCategory, Qt::CaseInsensitive) == 0;

        foodTable->setRowHidden(
            i, !(matchesSearch && matchesStatus && matchesCategory)
            );
    }

    // RECIPIENT TABLE
    recipientTable->clearContents();
    recipientTable->setRowCount(recipientCount);

    for (int i = 0; i < recipientCount; ++i) {
        const Recipient &recipient = recipientList[i];
        recipientTable->setItem(i, 0, createCell(recipient.name));
        recipientTable->setItem(i, 1, createCell(recipient.contact));
        recipientTable->setItem(i, 2, createCell(recipient.address));
        recipientTable->setItem(i, 3, createCell(recipient.categoryNeeded));
        recipientTable->setItem(
            i, 4, createCell(QString::number(recipient.requestedQuantity))
            );
        recipientTable->setItem(
            i, 5, createCell(QString::number(recipient.remainingQuantity))
            );
    }

    // DISTRIBUTION HISTORY TABLE
    distributionTable->clearContents();
    distributionTable->setRowCount(distributionCount);

    for (int i = 0; i < distributionCount; ++i) {
        const Distribution &distribution = distributionList[i];

        distributionTable->setItem(
            i, 0, createCell(QString::number(i + 1))
            );
        distributionTable->setItem(
            i, 1, createCell(distribution.foodName)
            );
        distributionTable->setItem(
            i, 2, createCell(donorNameForFoodId(distribution.foodId))
            );
        distributionTable->setItem(
            i, 3, createCell(distribution.recipientName)
            );
        distributionTable->setItem(
            i, 4, createCell(QString::number(distribution.quantity))
            );
        distributionTable->setItem(
            i, 5, createCell(
                distribution.distributionDate.toString("yyyy-MM-dd")
                )
            );
        distributionTable->setItem(i, 6, createCell("Completed"));
    }

    foodTable->setToolTip(
        foodCount == 0
            ? "No food donations have been registered yet."
            : "Food donations sorted by expiry date. Select a row to edit or delete."
        );
    recipientTable->setToolTip(
        recipientCount == 0
            ? "No recipients have been registered yet."
            : "Registered FoodLoop recipients."
        );
    distributionTable->setToolTip(
        distributionCount == 0
            ? "No distributions have been completed yet."
            : "Saved records of completed food distributions."
        );

    refreshReports();
}

void MainWindow::refreshReports()
{
    const int totalDonations = foodCount;
    const int availableItems = availableFoodCount();
    const int remainingUnits = remainingInventoryUnits();
    const int distributedUnits = distributedUnitsCount();
    const int expiredItems = expiredFoodItemCount();
    const int expiringItems = expiringTodayCount() + expiringWithinThreeDaysCount();
    const int pendingUnits = pendingRequestUnits();

    totalDonationsReportLabel->setText(QString::number(totalDonations));
    availableItemsReportLabel->setText(QString::number(availableItems));
    remainingUnitsReportLabel->setText(QString::number(remainingUnits));
    distributedUnitsReportLabel->setText(QString::number(distributedUnits));
    expiredItemsReportLabel->setText(QString::number(expiredItems));
    pendingUnitsReportLabel->setText(QString::number(pendingUnits));

    const QStringList metrics = {
        "Total donation records",
        "Available food items",
        "Remaining food units",
        "Distributed food units",
        "Expired food items",
        "Items expiring today or within 3 days",
        "Registered recipients",
        "Pending request units",
        "Completed distribution records"
    };

    const QStringList values = {
        QString::number(totalDonations),
        QString::number(availableItems),
        QString::number(remainingUnits),
        QString::number(distributedUnits),
        QString::number(expiredItems),
        QString::number(expiringItems),
        QString::number(recipientCount),
        QString::number(pendingUnits),
        QString::number(distributionCount)
    };

    const QStringList descriptions = {
        "Number of food donation entries registered.",
        "Food entries with remaining quantity and a valid, non-expired date.",
        "Total quantity currently remaining across all food entries.",
        "Total quantity allocated through the matching system.",
        "Food entries past their expiry date that still have quantity remaining.",
        "Food entries expiring today or within the next three days, excluding already expired items.",
        "Number of registered recipient records.",
        "Total unfulfilled quantity across all recipient requests.",
        "Number of saved allocation records."
    };

    reportTable->clearContents();
    reportTable->setRowCount(metrics.size());

    for (int i = 0; i < metrics.size(); ++i) {
        reportTable->setItem(i, 0, createCell(metrics[i]));
        reportTable->setItem(i, 1, createCell(values[i]));
        reportTable->setItem(i, 2, createCell(descriptions[i]));
    }
}

void MainWindow::exportReportsCsv()
{
    const QString fileName = QFileDialog::getSaveFileName(
        this,
        "Export FoodLoop Report",
        "FoodLoop_Report.csv",
        "CSV Files (*.csv)"
        );

    if (fileName.isEmpty())
        return;

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(
            this, "Export Failed",
            "The report file could not be created. Check the selected folder permissions."
            );
        return;
    }

    QTextStream out(&file);
    out << "FoodLoop Reports and Statistics\n";
    out << "Generated Date," << QDate::currentDate().toString("yyyy-MM-dd") << "\n";
    out << "Metric,Value,Description\n";
    out << "Total donation records," << foodCount
        << ",Number of food donation entries registered\n";
    out << "Available food items," << availableFoodCount()
        << ",Food entries with remaining quantity and valid expiry date\n";
    out << "Remaining food units," << remainingInventoryUnits()
        << ",Total quantity remaining in inventory\n";
    out << "Distributed food units," << distributedUnitsCount()
        << ",Total quantity allocated through matching\n";
    out << "Expired food items," << expiredFoodItemCount()
        << ",Expired entries with remaining quantity\n";
    out << "Items expiring within 3 days," << expiringSoonCount()
        << ",Entries expiring today or within three days\n";
    out << "Registered recipients," << recipientCount
        << ",Number of registered recipient records\n";
    out << "Pending request units," << pendingRequestUnits()
        << ",Total unfulfilled recipient quantity\n";
    out << "Completed distribution records," << distributionCount
        << ",Number of saved allocation records\n";

    file.close();
    QMessageBox::information(
        this, "Export Complete",
        "FoodLoop report exported successfully:\n" + fileName
        );
}
