
#include "RecipientForm.h"
#include "FoodLoopData.h"
#include "FoodLogic.h"
#include "FileManager.h"

#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QPushButton>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>

static bool validRecipientContact(const QString &contact)
{
    if (contact.length() < 10 || contact.length() > 13)
        return false;

    for (QChar ch : contact) {
        if (!ch.isDigit())
            return false;
    }

    return true;
}

RecipientForm::RecipientForm(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("FoodLoop - Recipient Registration");
    resize(480, 360);

    nameInput = new QLineEdit(this);
    nameInput->setPlaceholderText("Enter recipient name");

    contactInput = new QLineEdit(this);
    contactInput->setPlaceholderText("e.g. 03001234567");
    contactInput->setMaxLength(13);

    addressInput = new QLineEdit(this);
    addressInput->setPlaceholderText("Enter complete address");

    categoryInput = new QComboBox(this);

    categoryInput->addItems({
        "Cooked Meals",
        "Bakery",
        "Fruits",
        "Vegetables",
        "Dairy",
        "Other",
        "Any"
    });

    quantityInput = new QSpinBox(this);
    quantityInput->setRange(1, 10000);
    quantityInput->setValue(1);
    quantityInput->setSuffix(" units");

    auto *form = new QFormLayout;

    form->addRow("Recipient / Organization *", nameInput);
    form->addRow("Contact Number *", contactInput);
    form->addRow("Address *", addressInput);
    form->addRow("Food Category Needed *", categoryInput);
    form->addRow("Required Quantity *", quantityInput);

    auto *submit = new QPushButton("Register Recipient", this);
    auto *clear = new QPushButton("Clear Form", this);

    auto *buttons = new QHBoxLayout;
    buttons->addWidget(submit);
    buttons->addWidget(clear);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addLayout(buttons);

    connect(submit, &QPushButton::clicked,
            this, &RecipientForm::submitRecipient);

    connect(clear, &QPushButton::clicked,
            this, &RecipientForm::clearForm);
}

void RecipientForm::submitRecipient()
{
    QString name = nameInput->text().trimmed();
    QString contact = contactInput->text().trimmed();
    QString address = addressInput->text().trimmed();

    // REQUIRED FIELD VALIDATION
    if (name.isEmpty() ||
        contact.isEmpty() ||
        address.isEmpty()) {

        QMessageBox::warning(
            this, "Missing Information",
            "Please enter recipient name, contact and address."
            );
        return;
    }

    // CONTACT VALIDATION
    if (!validRecipientContact(contact)) {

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
            "Requested quantity must be greater than zero."
            );
        return;
    }

    // DUPLICATE RECIPIENT CHECK
    for (int i = 0; i < recipientCount; ++i) {

        if (recipientList[i].contact == contact) {

            auto answer = QMessageBox::question(
                this,
                "Possible Duplicate",
                "A recipient with this contact number "
                "is already registered.\n"
                "Do you still want to register another request?",
                QMessageBox::Yes | QMessageBox::No
                );

            if (answer != QMessageBox::Yes)
                return;

            break;
        }
    }

    // CREATE RECIPIENT RECORD
    Recipient recipient;

    recipient.name = name;
    recipient.contact = contact;
    recipient.address = address;
    recipient.categoryNeeded = categoryInput->currentText();

    recipient.requestedQuantity = quantityInput->value();
    recipient.remainingQuantity = quantityInput->value();

    // ADD TO SHARED DATA
    if (!addRecipient(recipient)) {

        QMessageBox::warning(
            this, "Unable to Register",
            "Recipient could not be registered. "
            "Check storage capacity and data."
            );
        return;
    }

    // SAVE DATA
    if (!saveAllData()) {

        QMessageBox::critical(
            this, "Save Failed",
            "Recipient was registered in memory, but permanent "
            "saving failed. Do not close the application "
            "until the saving problem is resolved."
            );

        emit dataUpdated();
        return;
    }

    QMessageBox::information(
        this, "Registration Successful",
        "Recipient registered and saved successfully!"
        );

    clearForm();
    emit dataUpdated();
}

void RecipientForm::clearForm()
{
    nameInput->clear();
    contactInput->clear();
    addressInput->clear();

    categoryInput->setCurrentIndex(0);
    quantityInput->setValue(1);

    nameInput->setFocus();
}
