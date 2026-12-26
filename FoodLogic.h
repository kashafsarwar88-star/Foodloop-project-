#ifndef FOODLOGIC_H
#define FOODLOGIC_H

#include "FoodLoopData.h"
#include <QString>
#include <QStringList>

bool addFoodItem(const FoodItem &item);
bool updateFoodItem(int foodId, const FoodItem &updatedItem);
bool deleteFoodItem(int foodId, QString *reason = nullptr);

bool addRecipient(const Recipient &recipient);
void sortFoodByExpiry();
QStringList matchFoodToRecipients();

int availableFoodCount();
int expiringSoonCount(int days = 3);
int distributedUnitsCount();

#endif // FOODLOGIC_H
