
#include "DonorForm.h"
#include "FoodLoopData.h"
#include "FoodLogic.h"
#include "FileManager.h"

#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QDateEdit>
#include <QPushButton>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QMessageBox>
#include <QDate>

static bool validContact(const QString &contact)
{
    if (contact.length() < 10 || contact.length() > 13)
        return false;

    for (QChar ch : contact) {
        if (!ch.isDigit())
            return false;
    }

    return true;
}

DonorForm::DonorForm(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("FoodLoop - Donor Registration");
    resize(500, 380);

    donorNameInput = new QLineEdit(this);
    donorNameInput->setPlaceholderText("Enter donor name");

    contactInput = new QLineEdit(this);
    contactInput->setPlaceholderText("e.g. 03001234567");
    contactInput->setMaxLength(13);

    foodNameInput = new QLineEdit(this);
    foodNameInput->setPlaceholderText("Enter food item");

    categoryInput = new QComboBox(this);
    categoryInput->addItems({
        "Cooked Meals",
        "Bakery",
        "Fruits",
        "Vegetables",
        "Dairy",
        "Other"
    });

    quantityInput = new QSpinBox(this);
    quantityInput->setRange(1, 10000);
    quantityInput->setValue(1);
    quantityInput->setSuffix(" units");

    expiryDateInput = new QDateEdit(QDate::currentDate(), this);
    expiryDateInput->setCalendarPopup(true);
    expiryDateInput->setDisplayFormat("yyyy-MM-dd");
    expiryDateInput->setMinimumDate(QDate::currentDate());

    auto *form = new QFormLayout;

    form->addRow("Donor Name *", donorNameInput);
    form->addRow("Contact Number *", contactInput);
    form->addRow("Food Item *", foodNameInput);
    form->addRow("Category *", categoryInput);
    form->addRow("Quantity *", quantityInput);
    form->addRow("Expiry Date *", expiryDateInput);

    auto *submit = new QPushButton("Submit Donation", this);
    auto *clear = new QPushButton("Clear Form", this);

    auto *buttons = new QHBoxLayout;
    buttons->addWidget(submit);
    buttons->addWidget(clear);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addLayout(buttons);

    connect(submit, &QPushButton::clicked,
            this, &DonorForm::submitDonation);

    connect(clear, &QPushButton::clicked,
            this, &DonorForm::clearForm);
}

void DonorForm::submitDonation()
{
    QString name = donorNameInput->text().trimmed();
    QString contact = contactInput->text().trimmed();
    QString foodName = foodNameInput->text().trimmed();

    // REQUIRED FIELD VALIDATION
    if (name.isEmpty() || contact.isEmpty() || foodName.isEmpty()) {
        QMessageBox::warning(
            this, "Missing Information",
            "Please complete all required fields."
            );
        return;
    }

    // CONTACT VALIDATION
    if (!validContact(contact)) {
        QMessageBox::warning(
            this, "Invalid Contact",
            "Contact must contain 10 to 13 digits only."
            );
        contactInput->setFocus();
        return;
    }

    // QUANTITY VALIDATION
    if (quantityInput->value() <= 0) {
        QMessageBox::warning(
            this, "Invalid Quantity",
            "Food quantity must be greater than zero."
            );
        return;
    }

    // EXPIRY VALIDATION
    if (!expiryDateInput->date().isValid() ||
        expiryDateInput->date() < QDate::currentDate()) {
        QMessageBox::warning(
            this, "Invalid Expiry Date",
            "Expiry date cannot be in the past."
            );
        return;
    }

    // DUPLICATE DONATION CHECK
    for (int i = 0; i < foodCount; ++i) {

        const FoodItem &existing = foodList[i];

        if (existing.donorContact == contact &&
            existing.foodName.compare(
                foodName, Qt::CaseInsensitive) == 0 &&
            existing.category == categoryInput->currentText() &&
            existing.expiryDate == expiryDateInput->date()) {

            auto answer = QMessageBox::question(
                this,
                "Possible Duplicate",
                "A similar donation already exists.\n"
                "Do you still want to add this donation?",
                QMessageBox::Yes | QMessageBox::No
                );

            if (answer != QMessageBox::Yes)
                return;

            break;
        }
    }

    // CREATE FOOD RECORD
    FoodItem item;

    item.donorName = name;
    item.donorContact = contact;
    item.foodName = foodName;
    item.category = categoryInput->currentText();
    item.quantity = quantityInput->value();
    item.expiryDate = expiryDateInput->date();

    // ADD TO SHARED DATA
    if (!addFoodItem(item)) {
        QMessageBox::warning(
            this, "Unable to Add",
            "Food could not be added. Check storage capacity and data."
            );
        return;
    }

    // SAVE DATA
    if (!saveAllData()) {
        QMessageBox::critical(
            this, "Save Failed",
            "Donation was added in memory, but permanent saving failed. "
            "Do not close the application until the saving problem is resolved."
            );
        emit dataUpdated();
        return;
    }

    QMessageBox::information(
        this, "Donation Successful",
        "Food donation registered and saved successfully!"
        );

    clearForm();
    emit dataUpdated();
}

void DonorForm::clearForm()
{
    donorNameInput->clear();
    contactInput->clear();
    foodNameInput->clear();

    categoryInput->setCurrentIndex(0);
    quantityInput->setValue(1);
    expiryDateInput->setDate(QDate::currentDate());

    donorNameInput->setFocus();
}
