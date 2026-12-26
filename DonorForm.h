#ifndef DONORFORM_H
#define DONORFORM_H

#include <QDialog>

class QLineEdit;      // name , phone no , ya khany ka naam on just single line
class QComboBox;      // drop down menu list
class QSpinBox;       // quantity
class QDateEdit;      // expiry date

class DonorForm : public QDialog
{
    Q_OBJECT
public:
    explicit DonorForm(QWidget *parent = nullptr);

signals:
    void dataUpdated();

private slots:
    void submitDonation();
    void clearForm();

private:
    QLineEdit *donorNameInput;
    QLineEdit *contactInput;
    QLineEdit *foodNameInput;
    QComboBox *categoryInput;
    QSpinBox *quantityInput;
    QDateEdit *expiryDateInput;
};

#endif
