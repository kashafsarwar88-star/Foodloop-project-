#ifndef FOODLOOPDATA_H
#define FOODLOOPDATA_H

#include <QString>
#include <QDate>

const int MAX_ITEMS = 100;

struct FoodItem {
    int id = 0;
    QString donorName;
    QString donorContact;
    QString foodName;
    QString category;
    int quantity = 0;          // Remaining available quantity
    QDate expiryDate;
};

struct Recipient {
    int id = 0;
    QString name;
    QString contact;
    QString address;
    QString categoryNeeded;
    int requestedQuantity = 0;
    int remainingQuantity = 0;
};

struct Distribution {
    int foodId = 0;
    int recipientId = 0;
    QString foodName;
    QString recipientName;
    int quantity = 0;
    QDate distributionDate;
};

extern FoodItem foodList[MAX_ITEMS];
extern int foodCount;

extern Recipient recipientList[MAX_ITEMS];
extern int recipientCount;

extern Distribution distributionList[MAX_ITEMS * 5];
extern int distributionCount;

#endif
