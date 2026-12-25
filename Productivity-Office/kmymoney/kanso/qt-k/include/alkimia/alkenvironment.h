#pragma once
class QProcess;
class AlkEnvironment {
public:
    static void checkForAppImageEnvironment(const char*) {}
    static bool isRunningAsAppImage() { return false; }
    static void removeAppImagePathFromLinkLoaderLibPath(QProcess*) {}
};
