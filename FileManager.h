
#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <QString>

bool saveAllData(const QString &fileName = "foodloop_data.txt");

bool loadAllData(const QString &fileName = "foodloop_data.txt");

bool createDataBackup(const QString &fileName = "foodloop_data.txt");

bool restoreDataBackup(const QString &fileName = "foodloop_data.txt");

QString getBackupFilePath(const QString &fileName = "foodloop_data.txt");

#endif // FILEMANAGER_H
