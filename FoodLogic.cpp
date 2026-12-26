
#include "FoodLogic.h"

#include <QDate>
#include <QtGlobal>

// Add a new food donation.
bool addFoodItem(const FoodItem &item)
{
    if (foodCount >= MAX_ITEMS ||
        item.quantity <= 0 ||
        !item.expiryDate.isValid() ||
        item.foodName.trimmed().isEmpty() ||
        item.donorName.trimmed().isEmpty() ||
        item.category.trimmed().isEmpty()) {
        return false;
    }

    int nextId = 1;

    for (int i = 0; i < foodCount; ++i) {
        nextId = qMax(nextId, foodList[i].id + 1);
    }

    FoodItem copy = item;
    copy.id = nextId;

    foodList[foodCount++] = copy;

    sortFoodByExpiry();

    return true;
}

// Update an existing food donation.
bool updateFoodItem(int foodId, const FoodItem &updatedItem)
{
    if (updatedItem.quantity < 0 ||
        !updatedItem.expiryDate.isValid() ||
        updatedItem.foodName.trimmed().isEmpty() ||
        updatedItem.donorName.trimmed().isEmpty() ||
        updatedItem.category.trimmed().isEmpty()) {
        return false;
    }

    for (int i = 0; i < foodCount; ++i) {
        if (foodList[i].id == foodId) {

            FoodItem copy = updatedItem;
            copy.id = foodId;

            foodList[i] = copy;

            sortFoodByExpiry();

            return true;
        }
    }

    return false;
}

// Delete a donation while protecting distribution history.
bool deleteFoodItem(int foodId, QString *reason)
{
    for (int i = 0; i < distributionCount; ++i) {

        if (distributionList[i].foodId == foodId) {

            if (reason) {
                *reason =
                    "This donation has completed distribution history "
                    "and cannot be deleted.";
            }

            return false;
        }
    }

    for (int i = 0; i < foodCount; ++i) {

        if (foodList[i].id == foodId) {

            for (int j = i; j < foodCount - 1; ++j) {
                foodList[j] = foodList[j + 1];
            }

            --foodCount;

            if (reason) {
                reason->clear();
            }

            return true;
        }
    }

    if (reason) {
        *reason = "The selected donation could not be found.";
    }

    return false;
}

// Register a recipient.
bool addRecipient(const Recipient &recipient)
{
    if (recipientCount >= MAX_ITEMS ||
        recipient.requestedQuantity <= 0 ||
        recipient.name.trimmed().isEmpty()) {
        return false;
    }

    int nextId = 1;

    for (int i = 0; i < recipientCount; ++i) {
        nextId = qMax(nextId, recipientList[i].id + 1);
    }

    Recipient copy = recipient;

    copy.id = nextId;
    copy.remainingQuantity = copy.requestedQuantity;

    recipientList[recipientCount++] = copy;

    return true;
}

// Sort food donations by earliest expiry date first.
void sortFoodByExpiry()
{
    for (int i = 0; i < foodCount - 1; ++i) {

        for (int j = 0; j < foodCount - i - 1; ++j) {

            if (foodList[j].expiryDate > foodList[j + 1].expiryDate) {

                FoodItem temp = foodList[j];

                foodList[j] = foodList[j + 1];

                foodList[j + 1] = temp;
            }
        }
    }
}

// SMART FOOD MATCHING ENGINE
QStringList matchFoodToRecipients()
{
    QStringList results;

    sortFoodByExpiry();

    const QDate today = QDate::currentDate();

    int totalAllocated = 0;

    bool capacityReached = false;

    // Process food donations in expiry-date order.
    for (int f = 0; f < foodCount; ++f) {

        FoodItem &food = foodList[f];

        // Ignore expired or unavailable food.
        if (food.quantity <= 0 ||
            !food.expiryDate.isValid() ||
            food.expiryDate < today) {
            continue;
        }

        // First pass: prioritize recipients requesting
        // this exact food category.
        // Second pass: recipients accepting Any category.
        for (int pass = 0; pass < 2; ++pass) {

            for (int r = 0; r < recipientCount; ++r) {

                Recipient &recipient = recipientList[r];

                if (food.quantity <= 0) {
                    break;
                }

                if (recipient.remainingQuantity <= 0) {
                    continue;
                }

                const bool acceptsAny =
                    recipient.categoryNeeded.compare(
                        "Any",
                        Qt::CaseInsensitive
                        ) == 0;

                // Pass 0 = exact category.
                // Pass 1 = Any category.
                if (pass == 0 && acceptsAny) {
                    continue;
                }

                if (pass == 1 && !acceptsAny) {
                    continue;
                }

                // Check category compatibility.
                if (!acceptsAny &&
                    food.category.compare(
                        recipient.categoryNeeded,
                        Qt::CaseInsensitive
                        ) != 0) {
                    continue;
                }

                // Check distribution history capacity.
                if (distributionCount >= MAX_ITEMS * 5) {

                    capacityReached = true;
                    break;
                }

                // Calculate allocation quantity.
                const int allocated = qMin(
                    food.quantity,
                    recipient.remainingQuantity
                    );

                if (allocated <= 0) {
                    continue;
                }

                // Create permanent distribution record.
                Distribution record;

                record.foodId = food.id;
                record.recipientId = recipient.id;
                record.foodName = food.foodName;
                record.recipientName = recipient.name;
                record.quantity = allocated;
                record.distributionDate = today;

                distributionList[distributionCount++] = record;

                // Update inventory.
                food.quantity -= allocated;

                // Update recipient request.
                recipient.remainingQuantity -= allocated;

                totalAllocated += allocated;

                // Add result message.
                results << QString(
                               "%1 unit(s) of %2 allocated to %3."
                               )
                               .arg(allocated)
                               .arg(food.foodName, recipient.name);
            }

            if (capacityReached || food.quantity <= 0) {
                break;
            }
        }

        if (capacityReached) {
            break;
        }
    }

    // Matching summary.
    if (totalAllocated == 0) {

        results << "No suitable food match was found.";

        results << "Check food categories, available quantities, "
                   "recipient requests and expiry dates.";

    } else {

        results << "";

        results << QString(
            "MATCHING COMPLETED SUCCESSFULLY!"
            );

        results << QString(
                       "Total distributed units: %1"
                       ).arg(totalAllocated);
    }

    if (capacityReached) {

        results << "";

        results << "WARNING: Distribution history capacity reached. "
                   "Some requests may remain unfulfilled.";
    }

    return results;
}

// Count available food items.
int availableFoodCount()
{
    int count = 0;

    const QDate today = QDate::currentDate();

    for (int i = 0; i < foodCount; ++i) {

        if (foodList[i].quantity > 0 &&
            foodList[i].expiryDate >= today) {

            ++count;
        }
    }

    return count;
}

// Count items expiring within a specified number of days.
int expiringSoonCount(int days)
{
    int count = 0;

    const QDate today = QDate::currentDate();

    for (int i = 0; i < foodCount; ++i) {

        const int remainingDays =
            today.daysTo(foodList[i].expiryDate);

        if (foodList[i].quantity > 0 &&
            remainingDays >= 0 &&
            remainingDays <= days) {

            ++count;
        }
    }

    return count;
}

// Calculate total distributed units.
int distributedUnitsCount()
{
    int total = 0;

    for (int i = 0; i < distributionCount; ++i) {
        total += distributionList[i].quantity;
    }

    return total;
}
