
#include "FileManager.h"
#include "FoodLoopData.h"
#include "FoodLogic.h"

#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QTextStream>
#include <QStringList>
#include <QDate>
#include <QByteArray>

// Get backup file location
QString getBackupFilePath(const QString &fileName)
{
    return fileName + ".bak";
}

// Safely format text fields
static QString safeField(QString value)
{
    value.replace("|", " ");
    value.replace("\n", " ");
    value.replace("\r", " ");
    return value;
}

// Create backup of existing data
bool createDataBackup(const QString &fileName)
{
    QFile original(fileName);

    if (!original.exists())
        return true;

    if (!original.open(QIODevice::ReadOnly))
        return false;

    QByteArray data = original.readAll();
    original.close();

    QSaveFile backup(getBackupFilePath(fileName));

    if (!backup.open(QIODevice::WriteOnly))
        return false;

    if (backup.write(data) != data.size()) {
        backup.cancelWriting();
        return false;
    }

    return backup.commit();
}

// Restore backup to the main data file
bool restoreDataBackup(const QString &fileName)
{
    QFile backup(getBackupFilePath(fileName));

    if (!backup.exists() || !backup.open(QIODevice::ReadOnly))
        return false;

    QByteArray data = backup.readAll();
    backup.close();

    QSaveFile restored(fileName);

    if (!restored.open(QIODevice::WriteOnly))
        return false;

    if (restored.write(data) != data.size()) {
        restored.cancelWriting();
        return false;
    }

    return restored.commit();
}

// Save all FoodLoop records safely
bool saveAllData(const QString &fileName)
{
    // Backup existing records before overwriting
    if (QFile::exists(fileName)) {
        if (!createDataBackup(fileName))
            return false;
    }

    QSaveFile file(fileName);

    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;

    QTextStream out(&file);

    out << "FOODLOOP_DATA_V1\n";

    // Save food donations
    for (int i = 0; i < foodCount; ++i) {

        const FoodItem &f = foodList[i];

        out << "F|"
            << f.id << "|"
            << safeField(f.donorName) << "|"
            << safeField(f.donorContact) << "|"
            << safeField(f.foodName) << "|"
            << safeField(f.category) << "|"
            << f.quantity << "|"
            << f.expiryDate.toString(Qt::ISODate)
            << "\n";
    }

    // Save recipients
    for (int i = 0; i < recipientCount; ++i) {

        const Recipient &r = recipientList[i];

        out << "R|"
            << r.id << "|"
            << safeField(r.name) << "|"
            << safeField(r.contact) << "|"
            << safeField(r.address) << "|"
            << safeField(r.categoryNeeded) << "|"
            << r.requestedQuantity << "|"
            << r.remainingQuantity
            << "\n";
    }

    // Save distribution history
    for (int i = 0; i < distributionCount; ++i) {

        const Distribution &d = distributionList[i];

        out << "D|"
            << d.foodId << "|"
            << d.recipientId << "|"
            << safeField(d.foodName) << "|"
            << safeField(d.recipientName) << "|"
            << d.quantity << "|"
            << d.distributionDate.toString(Qt::ISODate)
            << "\n";
    }

    out.flush();

    if (out.status() != QTextStream::Ok) {
        file.cancelWriting();
        return false;
    }

    return file.commit();
}

// Read and validate a data file
static bool readDataFile(
    const QString &fileName,
    FoodItem loadedFood[],
    int &fCount,
    Recipient loadedRecipients[],
    int &rCount,
    Distribution loadedDistributions[],
    int &dCount)
{
    QFile file(fileName);

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return false;

    QTextStream in(&file);

    if (in.atEnd() || in.readLine() != "FOODLOOP_DATA_V1")
        return false;

    fCount = 0;
    rCount = 0;
    dCount = 0;

    while (!in.atEnd()) {

        QString line = in.readLine();

        if (line.trimmed().isEmpty())
            continue;

        QStringList p = line.split("|");

        if (p.value(0) == "F" && p.size() == 8) {

            if (fCount >= MAX_ITEMS)
                return false;

            bool idOk, qtyOk;

            FoodItem f;

            f.id = p[1].toInt(&idOk);
            f.quantity = p[6].toInt(&qtyOk);

            f.donorName = p[2];
            f.donorContact = p[3];
            f.foodName = p[4];
            f.category = p[5];
            f.expiryDate = QDate::fromString(p[7], Qt::ISODate);

            if (!idOk || !qtyOk ||
                f.id <= 0 ||
                f.quantity < 0 ||
                !f.expiryDate.isValid())
                return false;

            loadedFood[fCount++] = f;
        }

        else if (p.value(0) == "R" && p.size() == 8) {

            if (rCount >= MAX_ITEMS)
                return false;

            bool idOk, requestedOk, remainingOk;

            Recipient r;

            r.id = p[1].toInt(&idOk);
            r.name = p[2];
            r.contact = p[3];
            r.address = p[4];
            r.categoryNeeded = p[5];

            r.requestedQuantity = p[6].toInt(&requestedOk);
            r.remainingQuantity = p[7].toInt(&remainingOk);

            if (!idOk || !requestedOk || !remainingOk ||
                r.id <= 0 ||
                r.requestedQuantity < 0 ||
                r.remainingQuantity < 0 ||
                r.remainingQuantity > r.requestedQuantity)
                return false;

            loadedRecipients[rCount++] = r;
        }

        else if (p.value(0) == "D" && p.size() == 7) {

            if (dCount >= MAX_ITEMS * 5)
                return false;

            bool foodIdOk, recipientIdOk, qtyOk;

            Distribution d;

            d.foodId = p[1].toInt(&foodIdOk);
            d.recipientId = p[2].toInt(&recipientIdOk);
            d.foodName = p[3];
            d.recipientName = p[4];
            d.quantity = p[5].toInt(&qtyOk);
            d.distributionDate =
                QDate::fromString(p[6], Qt::ISODate);

            if (!foodIdOk || !recipientIdOk || !qtyOk ||
                d.foodId <= 0 ||
                d.recipientId <= 0 ||
                d.quantity <= 0 ||
                !d.distributionDate.isValid())
                return false;

            loadedDistributions[dCount++] = d;
        }

        else {
            return false;
        }
    }

    return true;
}

// Load saved records with automatic backup recovery
bool loadAllData(const QString &fileName)
{
    FoodItem loadedFood[MAX_ITEMS];
    Recipient loadedRecipients[MAX_ITEMS];
    Distribution loadedDistributions[MAX_ITEMS * 5];

    int fCount = 0;
    int rCount = 0;
    int dCount = 0;

    // First try the main data file
    bool loaded = readDataFile(
        fileName,
        loadedFood, fCount,
        loadedRecipients, rCount,
        loadedDistributions, dCount
        );

    // If main file fails, try backup
    if (!loaded) {

        QString backupPath = getBackupFilePath(fileName);

        loaded = readDataFile(
            backupPath,
            loadedFood, fCount,
            loadedRecipients, rCount,
            loadedDistributions, dCount
            );

        if (!loaded)
            return false;

        // Restore recovered records
        restoreDataBackup(fileName);
    }

    // Update application records only after successful validation
    for (int i = 0; i < fCount; ++i)
        foodList[i] = loadedFood[i];

    for (int i = 0; i < rCount; ++i)
        recipientList[i] = loadedRecipients[i];

    for (int i = 0; i < dCount; ++i)
        distributionList[i] = loadedDistributions[i];

    foodCount = fCount;
    recipientCount = rCount;
    distributionCount = dCount;

    sortFoodByExpiry();

    return true;
}
