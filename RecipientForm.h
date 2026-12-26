#ifndef RECIPIENTFORM_H
#define RECIPIENTFORM_H

#include <QDialog>

class QLineEdit;
class QComboBox;
class QSpinBox;

class RecipientForm : public QDialog
{
    Q_OBJECT
public:
    explicit RecipientForm(QWidget *parent = nullptr);

signals:
    void dataUpdated();

private slots:
    void submitRecipient();
    void clearForm();

private:
    QLineEdit *nameInput;
    QLineEdit *contactInput;
    QLineEdit *addressInput;
    QComboBox *categoryInput;
    QSpinBox *quantityInput;
};

#endif
