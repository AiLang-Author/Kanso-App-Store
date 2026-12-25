#pragma once
/* Qt stand-in for the KDE Frameworks 6 surface KMyMoney 5.2 links. */
#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QStringList>
#include <QtCore/QVariant>
#include <QtCore/QSharedPointer>
#include <QtCore/QSettings>
#include <QtCore/QUrl>
#include <QtCore/QCommandLineParser>
#include <QtCore/QDate>
#include <QtCore/QDateTime>
#include <QtCore/QDebug>
#include <QtCore/QJsonObject>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonValue>
#include <QtCore/QList>
#include <QtCore/QMap>
#include <QtCore/QHash>
#include <QtCore/QPointer>
#include <QtCore/QStandardPaths>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QProcess>
#include <QtCore/QEventLoop>
#include <QtCore/QMetaType>
#include <QtCore/QCoreApplication>
#include <QtGui/QAction>
#include <QtGui/QIcon>
#include <QtGui/QColor>
#include <QtGui/QBrush>
#include <QtGui/QPalette>
#include <QtGui/QFont>
#include <QtGui/QKeySequence>
#include <QtGui/QTextDocument>
#include <QtWidgets/QWidget>
#include <QtWidgets/QMainWindow>
#include <QtWidgets/QDialog>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QTextEdit>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QMenu>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QToolBar>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QAbstractButton>
#include <QtWidgets/QTreeWidget>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QStackedWidget>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QFrame>
#include <QtWidgets/QAbstractItemView>
#include <QtGui/QStandardItemModel>
#include <QtCore/QIdentityProxyModel>
#include <QtCore/QSortFilterProxyModel>
#include <QtGui/QSyntaxHighlighter>
#include <QtWidgets/QApplication>
#include <QtGui/QWindow>
#include <QtGui/QUndoStack>
#include <QtXml/QDomDocument>
#include <QtNetwork/QNetworkAccessManager>

#include <functional>
#include <memory>
#include <type_traits>

class KConfigGroup;
class KSharedConfig;
class KActionCollection;
class KXMLGUIClient;
class KXMLGUIFactory;
class KXMLGUIBuilder;
class KGuiItem;
class KPluginMetaData;
class KMainWindow;
class KToolBar;
class KXmlGuiWindow;

class KSharedConfig;

QString kf6ConfigPath(const QString& fileName = QString());

class KLocalizedString {
public:
    KLocalizedString() = default;
    explicit KLocalizedString(const QString& text) : m_text(text) {}
    KLocalizedString subs(const QString& v) const { KLocalizedString n(*this); n.m_text = n.m_text.arg(v); return n; }
    KLocalizedString subs(int v) const { return subs(QString::number(v)); }
    KLocalizedString subs(uint v) const { return subs(QString::number(v)); }
    KLocalizedString subs(long v) const { return subs(QString::number(v)); }
    KLocalizedString subs(qlonglong v) const { return subs(QString::number(v)); }
    KLocalizedString subs(qulonglong v) const { return subs(QString::number(v)); }
    KLocalizedString subs(double v, int = 0, char = 'g', int = -1) const { return subs(QString::number(v)); }
    KLocalizedString subs(QChar v) const { return subs(QString(v)); }
    QString toString() const { return m_text; }
    QString untranslatedText() const { return m_text; }
    bool isEmpty() const { return m_text.isEmpty(); }
    static void setApplicationDomain(const char*) {}
    static void setApplicationDomain(const QByteArray&) {}
    static void setLanguages(const QStringList&) {}
private:
    QString m_text;
};

class KLazyLocalizedString {
public:
    constexpr KLazyLocalizedString() : m_text("") {}
    constexpr explicit KLazyLocalizedString(const char* text) : m_text(text ? text : "") {}
    constexpr const char* untranslatedText() const { return m_text; }
    QString toString() const { return QString::fromUtf8(m_text); }
    operator KLocalizedString() const { return KLocalizedString(toString()); }
private:
    const char* m_text;
};

#define kli18n(text) KLazyLocalizedString(text)
#define kli18nc(ctx, text) KLazyLocalizedString(text)
#define kli18ncp(ctx, sing, plur) KLazyLocalizedString(sing)

namespace kf6i18n_detail {
inline QString subst(QString s) { return s; }
template<typename T, typename... Rest>
QString subst(QString s, const T& value, const Rest&... rest) {
    if constexpr (std::is_same_v<std::decay_t<T>, QString>)
        s = s.arg(value);
    else if constexpr (std::is_same_v<std::decay_t<T>, QLatin1String>)
        s = s.arg(QString(value));
    else if constexpr (std::is_convertible_v<T, QString>)
        s = s.arg(QString(value));
    else
        s = s.arg(value);
    return subst(std::move(s), rest...);
}
}

template<typename... Args>
QString i18n(const char* text, const Args&... args) {
    return kf6i18n_detail::subst(QString::fromUtf8(text), args...);
}
template<typename... Args>
QString i18nc(const char*, const char* text, const Args&... args) {
    return i18n(text, args...);
}
template<typename... Args>
QString i18np(const char* sing, const char* plur, int n, const Args&... args) {
    return i18n(n == 1 ? sing : plur, n, args...);
}
template<typename... Args>
QString i18ncp(const char*, const char* sing, const char* plur, int n, const Args&... args) {
    return i18np(sing, plur, n, args...);
}
inline KLocalizedString ki18n(const char* text) { return KLocalizedString(QString::fromUtf8(text)); }
inline KLocalizedString ki18nc(const char*, const char* text) { return ki18n(text); }
inline KLocalizedString ki18np(const char* sing, const char* plur) { return KLocalizedString(QString::fromUtf8(sing) + QChar(0) + QString::fromUtf8(plur)); }

class KSharedConfig {
public:
    using Ptr = QSharedPointer<KSharedConfig>;
    enum OpenFlag { FullConfig = 0, SimpleConfig = 1 };
    Q_DECLARE_FLAGS(OpenFlags, OpenFlag)
    static Ptr openConfig(const QString& fileName = QString(), OpenFlags = FullConfig, QStandardPaths::StandardLocation = QStandardPaths::GenericConfigLocation);
    KConfigGroup group(const QString& name);
    void sync();
    void reparseConfiguration() { m_settings.sync(); }
    void deleteGroup(const QString& group) {
        m_settings.beginGroup(group);
        m_settings.remove(QString());
        m_settings.endGroup();
        m_settings.sync();
    }
    bool isValid() const { return true; }
    QString name() const { return m_file; }
    QSettings& settings() { return m_settings; }
    const QSettings& settings() const { return m_settings; }
    explicit KSharedConfig(const QString& file);
private:
    friend class KConfigGroup;
    QString m_file;
    QSettings m_settings;
};
Q_DECLARE_OPERATORS_FOR_FLAGS(KSharedConfig::OpenFlags)

class KSharedConfigPtr : public QSharedPointer<KSharedConfig> {
public:
    using QSharedPointer<KSharedConfig>::QSharedPointer;
    KSharedConfigPtr() = default;
    KSharedConfigPtr(const QSharedPointer<KSharedConfig>& other) : QSharedPointer<KSharedConfig>(other) {}
    KSharedConfig* constData() const { return data(); }
};

class KConfig : public KSharedConfig {
public:
    using KSharedConfig::KSharedConfig;
    static QString& mainConfigName() { static QString name = QStringLiteral("kmymoney/kmymoneyrc"); return name; }
    static void setMainConfigName(const QString& name) { mainConfigName() = name; }
};

class KConfigGroup {
public:
    enum WriteConfigFlag { Normal = 0, Persistent = 1, Global = 2, Localized = 4 };
    KConfigGroup() = default;
    KConfigGroup(const KSharedConfigPtr& cfg, const QString& group);
    KConfigGroup(const KConfigGroup& parent, const QString& group);
    KConfigGroup(KSharedConfig* cfg, const QString& group);
    bool isValid() const { return !m_cfg.isNull(); }
    QString name() const { return m_group; }
    KConfigGroup group(const QString& sub) const { return KConfigGroup(*this, sub); }
    bool hasKey(const QString& key) const;
    bool hasKey(const char* key) const { return hasKey(QString::fromUtf8(key)); }
    void deleteEntry(const QString& key);
    void deleteEntry(const char* key) { deleteEntry(QString::fromUtf8(key)); }
    void deleteGroup();
    void sync();
    bool exists() const { return isValid(); }
    QStringList keyList() const;
    QStringList groupList() const;
    KSharedConfigPtr config() const { return m_cfg; }

    template<typename T, typename = std::enable_if_t<!std::is_array<T>::value>>
    T readEntry(const QString& key, const T& def) const {
        if (m_cfg.isNull())
            return def;
        const QString path = m_group + QLatin1Char('/') + key;
        if (!m_cfg->settings().contains(path))
            return def;
        const QVariant v = m_cfg->settings().value(path);
        if constexpr (std::is_enum_v<T>)
            return static_cast<T>(v.toInt());
        else if constexpr (std::is_same_v<T, bool>)
            return v.toBool();
        else if constexpr (std::is_integral_v<T>)
            return static_cast<T>(v.toLongLong());
        else if constexpr (std::is_floating_point_v<T>)
            return static_cast<T>(v.toDouble());
        else
            return v.value<T>();
    }
    template<typename T, typename = std::enable_if_t<!std::is_array<T>::value>>
    T readEntry(const char* key, const T& def) const { return readEntry(QString::fromUtf8(key), def); }
    QString readEntry(const QString& key, const char* def) const { return readEntry(key, QString::fromUtf8(def ? def : "")); }
    QString readEntry(const char* key, const char* def) const { return readEntry(QString::fromUtf8(key), def); }
    template<typename T>
    QList<T> readEntry(const QString& key, const QList<T>& def) const {
        if (m_cfg.isNull())
            return def;
        const QString path = m_group + QLatin1Char('/') + key;
        if (!m_cfg->settings().contains(path))
            return def;
        return m_cfg->settings().value(path).value<QList<T>>();
    }
    template<typename T>
    QList<T> readEntry(const char* key, const QList<T>& def) const { return readEntry(QString::fromUtf8(key), def); }
    QString readEntry(const QString& key) const { return readEntry(key, QString()); }
    QString readEntry(const char* key) const { return readEntry(QString::fromUtf8(key), QString()); }
    void copyTo(KConfigGroup* other) const {
        if (!other || m_cfg.isNull()) return;
        const QString prefix = m_group + QLatin1Char('/');
        const QStringList keys = m_cfg->settings().allKeys();
        for (const QString& key : keys) {
            if (!key.startsWith(prefix)) continue;
            other->writeEntry(key.mid(prefix.size()), m_cfg->settings().value(key));
        }
    }
    void writeEntry(const QString& key, const char* value, int flags = Normal) { writeEntry(key, QString::fromUtf8(value ? value : ""), flags); }
    template<typename T>
    void writeEntry(const QString& key, const T& value, int = Normal) {
        if (m_cfg.isNull())
            return;
        QVariant stored;
        if constexpr (std::is_enum_v<T>)
            stored = static_cast<int>(value);
        else
            stored = QVariant::fromValue(value);
        m_cfg->settings().setValue(m_group + QLatin1Char('/') + key, stored);
        m_cfg->settings().sync();
    }
    template<typename T>
    void writeEntry(const char* key, const T& value, int flags = Normal) { writeEntry(QString::fromUtf8(key), value, flags); }

private:
    KSharedConfigPtr m_cfg;
    QString m_group;
};

class KGuiItem {
public:
    KGuiItem() = default;
    explicit KGuiItem(const QString& text, const QString& iconName = QString(), const QString& toolTip = QString(), const QString& whatsThis = QString())
        : m_text(text), m_icon(iconName), m_toolTip(toolTip), m_whatsThis(whatsThis) {}
    KGuiItem(const QString& text, const QIcon& icon, const QString& toolTip = QString(), const QString& whatsThis = QString())
        : m_text(text), m_qicon(icon), m_toolTip(toolTip), m_whatsThis(whatsThis) {}
    QString text() const { return m_text; }
    QString iconName() const { return m_icon; }
    QIcon icon() const { return m_qicon.isNull() ? QIcon::fromTheme(m_icon) : m_qicon; }
    QString toolTip() const { return m_toolTip; }
    QString whatsThis() const { return m_whatsThis; }
    bool isEnabled() const { return m_enabled; }
    void setEnabled(bool on) { m_enabled = on; }
    void setText(const QString& text) { m_text = text; }
    void setIcon(const QIcon& icon) { m_qicon = icon; }
    void setIconName(const QString& name) { m_icon = name; m_qicon = QIcon(); }
    void setToolTip(const QString& tip) { m_toolTip = tip; }
    void setWhatsThis(const QString& text) { m_whatsThis = text; }
    static void assign(QAbstractButton* button, const KGuiItem& item) {
        if (!button) return;
        button->setText(item.text());
        const QIcon ic = item.icon();
        if (!ic.isNull()) button->setIcon(ic);
        if (!item.toolTip().isEmpty()) button->setToolTip(item.toolTip());
        if (!item.whatsThis().isEmpty()) button->setWhatsThis(item.whatsThis());
        button->setEnabled(item.isEnabled());
    }
private:
    QString m_text;
    QString m_icon;
    QIcon m_qicon;
    QString m_toolTip;
    QString m_whatsThis;
    bool m_enabled = true;
};

namespace KStandardGuiItem {
KGuiItem ok();
KGuiItem cancel();
KGuiItem yes();
KGuiItem no();
KGuiItem cont();
KGuiItem discard();
KGuiItem save();
KGuiItem del();
KGuiItem close();
KGuiItem reset();
KGuiItem overwrite();
KGuiItem remove();
enum BidiMode { IgnoreRTL = 0, UseRTL = 1 };
inline KGuiItem help() { return KGuiItem(QStringLiteral("&Help")); }
inline KGuiItem back(BidiMode = IgnoreRTL) { return KGuiItem(QStringLiteral("&Back")); }
inline KGuiItem forward(BidiMode = IgnoreRTL) { return KGuiItem(QStringLiteral("&Forward")); }
inline KGuiItem find() { return KGuiItem(QStringLiteral("&Find")); }
inline KGuiItem clear() { return KGuiItem(QStringLiteral("&Clear")); }
inline KGuiItem print() { return KGuiItem(QStringLiteral("&Print")); }
}

namespace KMessageBox {
enum ButtonCode {
    Ok = 1,
    Cancel = 2,
    PrimaryAction = 3,
    SecondaryAction = 4,
    Continue = 5,
    Yes = PrimaryAction,
    No = SecondaryAction
};
enum Option {
    Notify = 1,
    AllowLink = 2,
    Dangerous = 4,
    NoExec = 16,
    WindowModal = 32,
    PlainText = 64
};
Q_DECLARE_FLAGS(Options, Option)
void error(QWidget* parent, const QString& text, const QString& title = QString(), Options options = Notify);
void detailedError(QWidget* parent, const QString& text, const QString& details, const QString& title = QString(), Options options = Notify);
void sorry(QWidget* parent, const QString& text, const QString& title = QString(), Options options = Notify);
void information(QWidget* parent, const QString& text, const QString& title = QString(), const QString& dontAskAgainName = QString(), Options options = Notify);
void informationList(QWidget* parent, const QString& text, const QStringList& details, const QString& title = QString(), const QString& dontAskAgainName = QString(), Options options = Notify);
ButtonCode questionTwoActions(QWidget* parent, const QString& text, const QString& title, const KGuiItem& primary, const KGuiItem& secondary, const QString& dontAskAgainName = QString(), Options options = Notify);
ButtonCode questionTwoActionsCancel(QWidget* parent, const QString& text, const QString& title, const KGuiItem& primary, const KGuiItem& secondary, const KGuiItem& cancel = KStandardGuiItem::cancel(), const QString& dontAskAgainName = QString(), Options options = Notify);
ButtonCode warningTwoActions(QWidget* parent, const QString& text, const QString& title, const KGuiItem& primary, const KGuiItem& secondary, const QString& dontAskAgainName = QString(), Options options = Notify);
ButtonCode warningTwoActionsCancel(QWidget* parent, const QString& text, const QString& title, const KGuiItem& primary, const KGuiItem& secondary, const KGuiItem& cancel = KStandardGuiItem::cancel(), const QString& dontAskAgainName = QString(), Options options = Notify);
ButtonCode warningContinueCancel(QWidget* parent, const QString& text, const QString& title = QString(), const KGuiItem& cont = KStandardGuiItem::cont(), const KGuiItem& cancel = KStandardGuiItem::cancel(), const QString& dontAskAgainName = QString(), Options options = Notify);
ButtonCode warningContinueCancelList(QWidget* parent, const QString& text, const QStringList& details, const QString& title = QString(), const KGuiItem& cont = KStandardGuiItem::cont(), const QString& dontAskAgainName = QString(), Options options = Notify);
void enableMessage(const QString& dontAskAgainName);
void enableAllMessages();
bool shouldBeShownContinue(const QString& dontAskAgainName);
inline QDialogButtonBox::StandardButton createKMessageBox(QDialog*, QDialogButtonBox* buttons, QMessageBox::Icon icon, const QString& text, const QStringList& strlist, const QString&, bool* checkboxReturn, Options, const QString& details = QString()) {
    QMessageBox box(icon, QStringLiteral("KMyMoney"), text);
    const QString extra = !details.isEmpty() ? details : strlist.join(QLatin1Char('\n'));
    if (!extra.isEmpty()) box.setDetailedText(extra);
    const auto std = buttons ? buttons->standardButtons() : QDialogButtonBox::Ok;
    box.setStandardButtons(static_cast<QMessageBox::StandardButtons>(int(std)));
    box.exec();
    if (checkboxReturn) *checkboxReturn = false;
    delete buttons;
    return static_cast<QDialogButtonBox::StandardButton>(int(box.standardButton(box.clickedButton())));
}
}
Q_DECLARE_OPERATORS_FOR_FLAGS(KMessageBox::Options)

class KAboutLicense {
public:
    enum Name { Unknown = 0, GPL, GPL_V2, LGPL, LGPL_V2, LGPL_V3, BSDL, Artistic, QPL, Custom, File };
};

class KAboutData {
public:
    enum License { License_Unknown = 0, License_GPL, License_GPL_V2, License_LGPL, License_BSD, License_File };
    KAboutData(const QString& componentName = QString(), const QString& displayName = QString(), const QString& version = QString(), const QString& shortDescription = QString(), int license = License_Unknown, const QString& copyright = QString(), const QString& otherText = QString(), const QString& homePage = QString(), const QString& bugAddress = QString());
    static void setApplicationData(const KAboutData& about);
    static KAboutData applicationData();
    KAboutData& addAuthor(const QString& name, const QString& task = QString(), const QString& email = QString(), const QString& web = QString());
    KAboutData& addCredit(const QString& name, const QString& task = QString(), const QString& email = QString(), const QString& web = QString());
    KAboutData& setOrganizationDomain(const QByteArray& domain);
    KAboutData& setDesktopFileName(const QString& name);
    KAboutData& setShortDescription(const QString& text) { m_short = text; return *this; }
    KAboutData& setLicense(KAboutLicense::Name license) { m_license = static_cast<int>(license); return *this; }
    KAboutData& setCopyrightStatement(const QString& text) { m_copyright = text; return *this; }
    KAboutData& setHomepage(const QString& url) { m_home = url; return *this; }
    KAboutData& setOtherText(const QString& text) { m_other = text; return *this; }
    KAboutData& addComponent(const QString& name, const QString& description = QString(), const QString& version = QString(), const QString& web = QString()) {
        m_components.append(name + QLatin1Char('\t') + description + QLatin1Char('\t') + version + QLatin1Char('\t') + web);
        return *this;
    }
    QString displayName() const { return m_display; }
    QString version() const { return m_version; }
    QString componentName() const { return m_component; }
    QString shortDescription() const { return m_short; }
    QString homepage() const { return m_home; }
    void setupCommandLine(QCommandLineParser* parser) {
        if (!parser)
            return;
        parser->addOption(QCommandLineOption(QStringList{QStringLiteral("author")}, QStringLiteral("Show author information")));
        parser->addOption(QCommandLineOption(QStringList{QStringLiteral("license")}, QStringLiteral("Show license information")));
    }
    void processCommandLine(QCommandLineParser*) {}
private:
    QString m_component, m_display, m_version, m_short, m_copyright, m_other, m_home, m_bugs, m_desktop;
    QStringList m_components;
    QByteArray m_domain;
    int m_license = License_Unknown;
};

class KAboutApplicationDialog : public QDialog {
    Q_OBJECT
public:
    explicit KAboutApplicationDialog(const KAboutData& about, QWidget* parent = nullptr);
};

class KCrash {
public:
    static void setEmergencySaveFunction(void (*fn)()) { s_fn = fn; }
    static void setEmergencySaveFunction(void (*fn)(int)) {
        static void (*stored)(int) = nullptr;
        stored = fn;
    }
    static void (*s_fn)();
};

class KStyleManager {
public:
    static void initStyle() {}
};

class KHelpClient {
public:
    static void invokeHelp(const QString& = QString(), const QString& = QString()) {}
};

class KColorScheme {
public:
    enum ColorSet { View, Window, Button, Selection, Tooltip, Complementary, Header };
    enum ForegroundRole { NormalText, InactiveText, ActiveText, LinkText, VisitedText, NegativeText, NeutralText, PositiveText };
    enum BackgroundRole { NormalBackground, AlternateBackground, ActiveBackground, LinkBackground, VisitedBackground, NegativeBackground, NeutralBackground, PositiveBackground };
    explicit KColorScheme(QPalette::ColorGroup group = QPalette::Active, ColorSet set = View);
    QBrush foreground(ForegroundRole role = NormalText) const;
    QBrush background(BackgroundRole role = NormalBackground) const;
    QPalette palette() const { return m_palette; }
    static QPalette createApplicationPalette(const KSharedConfigPtr&) { return QApplication::palette(); }
    static void adjustBackground(QPalette& palette, BackgroundRole role, QPalette::ColorRole color = QPalette::Base, ColorSet = View, const KSharedConfigPtr& = {}) {
        QColor tint = palette.color(color);
        if (role == PositiveBackground) tint = QColor(200, 240, 200);
        else if (role == NegativeBackground) tint = QColor(255, 210, 210);
        else if (role == NeutralBackground) tint = QColor(255, 236, 190);
        palette.setColor(color, tint);
    }
    static void adjustForeground(QPalette& palette, ForegroundRole role, QPalette::ColorRole color = QPalette::Text, ColorSet = View, const KSharedConfigPtr& = {}) {
        palette.setBrush(color, KColorScheme(QPalette::Active, View).foreground(role));
    }
private:
    QPalette m_palette;
    ColorSet m_set;
};

class KActionCollection : public QObject {
    Q_OBJECT
public:
    explicit KActionCollection(QObject* parent = nullptr, const QString& name = QString());
    QAction* addAction(const QString& name, QAction* action);
    QAction* addAction(const QString& name);
    QAction* addAction(const QString& name, const QObject* receiver, const char* slot);
    template<typename Receiver, typename Functor>
    std::enable_if_t<!std::is_convertible<Functor, const char*>::value, QAction*>
    addAction(const QString& name, const Receiver* context, Functor slot) {
        QAction* action = addAction(name);
        QObject::connect(action, &QAction::triggered, context, std::move(slot));
        return action;
    }
    QAction* action(const QString& name) const;
    QAction* action(const char* name) const { return name ? action(QString::fromUtf8(name)) : nullptr; }
    QAction* action(int index) const;
    QList<QAction*> actions() const { return m_order; }
    void setComponentName(const QString& name) { m_component = name; }
    QString componentName() const { return m_component; }
    void setConfigGroup(const QString& group) { m_configGroup = group; }
    void readSettings(KConfigGroup* = nullptr) {}
    void writeSettings(KConfigGroup* = nullptr) const {}
    void addAssociatedWidget(QWidget*) {}
    void removeAssociatedWidget(QWidget*) {}
    void addActions(const QList<QAction*>& actions) {
        for (QAction* action : actions) {
            if (!action)
                continue;
            const QString name = action->objectName().isEmpty() ? action->text() : action->objectName();
            addAction(name, action);
        }
    }
    void setDefaultShortcut(QAction* action, const QKeySequence& shortcut) {
        if (action)
            action->setShortcut(shortcut);
    }
    void removeAction(QAction* action) {
        if (!action)
            return;
        m_order.removeAll(action);
        for (auto it = m_byName.begin(); it != m_byName.end();) {
            if (it.value() == action)
                it = m_byName.erase(it);
            else
                ++it;
        }
    }
    static QList<KActionCollection*> allCollections() { return s_all; }
private:
    QString m_component;
    QString m_configGroup;
    QHash<QString, QAction*> m_byName;
    QList<QAction*> m_order;
    static QList<KActionCollection*> s_all;
};

class KToggleAction : public QAction {
    Q_OBJECT
public:
    explicit KToggleAction(QObject* parent);
    KToggleAction(const QString& text, QObject* parent);
};

class KDualAction : public KToggleAction {
    Q_OBJECT
public:
    explicit KDualAction(QObject* parent);
    void setActiveText(const QString& text) { m_active = text; updateText(); }
    void setInactiveText(const QString& text) { m_inactive = text; updateText(); }
    void setActiveIcon(const QIcon& icon) { m_activeIcon = icon; }
    void setInactiveIcon(const QIcon& icon) { m_inactiveIcon = icon; }
    bool isActive() const { return isChecked(); }
    void setActive(bool on) { setChecked(on); updateText(); }
    void setAutoToggle(bool on) { setCheckable(on); }
private:
    void updateText() { setText(isChecked() ? m_active : m_inactive); }
    QString m_active, m_inactive;
    QIcon m_activeIcon, m_inactiveIcon;
};

class KRecentFilesAction : public QAction {
    Q_OBJECT
public:
    explicit KRecentFilesAction(QObject* parent);
    void addUrl(const QUrl& url, const QString& title = QString());
    void removeUrl(const QUrl& url);
    QList<QUrl> urls() const { return m_urls; }
    void setUrls(const QList<QUrl>& urls) { m_urls = urls; rebuild(); }
    void setMaxItems(int n) { m_max = n; }
    void loadEntries(const KConfigGroup& group);
    void saveEntries(const KConfigGroup& group);
Q_SIGNALS:
    void urlSelected(const QUrl& url);
private:
    void rebuild();
    QList<QUrl> m_urls;
    int m_max = 10;
};

namespace KStandardAction {
enum StandardAction {
    ActionNone, New, Open, OpenRecent, Save, SaveAs, Revert, Close, Print, PrintPreview,
    Quit, Preferences, ShowMenubar, ShowStatusbar, KeyBindings, ConfigureToolbars,
    Undo, Redo, Cut, Copy, Paste, Find, Replace, AboutApp, HelpContents
};
const char* name(StandardAction action);
template<typename Receiver, typename Func>
QAction* make(StandardAction id, const QString& text, const Receiver* recv, Func slot, QObject* parent, bool checkable = false) {
    QAction* action = checkable ? new KToggleAction(text, parent) : new QAction(text, parent);
    action->setObjectName(QLatin1String(name(id)));
    if (auto* collection = qobject_cast<KActionCollection*>(parent))
        collection->addAction(QLatin1String(name(id)), action);
    if (recv && slot)
        QObject::connect(action, &QAction::triggered, recv, slot);
    return action;
}
template<typename Receiver, typename Func>
QAction* openNew(const Receiver* r, Func s, QObject* p) { return make(New, QObject::tr("&New"), r, s, p); }
template<typename Receiver, typename Func>
QAction* open(const Receiver* r, Func s, QObject* p) { return make(Open, QObject::tr("&Open..."), r, s, p); }
template<typename Receiver, typename Func>
KRecentFilesAction* openRecent(const Receiver* r, Func s, QObject* p) {
    auto* action = new KRecentFilesAction(p);
    action->setObjectName(QLatin1String(name(OpenRecent)));
    action->setText(QObject::tr("Open &Recent"));
    if (auto* collection = qobject_cast<KActionCollection*>(p))
        collection->addAction(QLatin1String(name(OpenRecent)), action);
    if (r && s)
        QObject::connect(action, &KRecentFilesAction::urlSelected, r, s);
    return action;
}
template<typename Receiver, typename Func>
QAction* save(const Receiver* r, Func s, QObject* p) { return make(Save, QObject::tr("&Save"), r, s, p); }
template<typename Receiver, typename Func>
QAction* saveAs(const Receiver* r, Func s, QObject* p) { return make(SaveAs, QObject::tr("Save &As..."), r, s, p); }
template<typename Receiver, typename Func>
QAction* close(const Receiver* r, Func s, QObject* p) { return make(Close, QObject::tr("&Close"), r, s, p); }
template<typename Receiver, typename Func>
QAction* quit(const Receiver* r, Func s, QObject* p) { return make(Quit, QObject::tr("&Quit"), r, s, p); }
template<typename Receiver, typename Func>
QAction* print(const Receiver* r, Func s, QObject* p) { return make(Print, QObject::tr("&Print..."), r, s, p); }
template<typename Receiver, typename Func>
QAction* printPreview(const Receiver* r, Func s, QObject* p) { return make(PrintPreview, QObject::tr("Print Pre&view"), r, s, p); }
template<typename Receiver, typename Func>
QAction* preferences(const Receiver* r, Func s, QObject* p) { return make(Preferences, QObject::tr("&Configure KMyMoney..."), r, s, p); }
template<typename Receiver, typename Func>
KToggleAction* showMenubar(const Receiver* r, Func s, QObject* p) {
    return static_cast<KToggleAction*>(make(ShowMenubar, QObject::tr("Show &Menubar"), r, s, p, true));
}
template<typename Receiver, typename Func>
KToggleAction* showStatusbar(const Receiver* r, Func s, QObject* p) {
    return static_cast<KToggleAction*>(make(ShowStatusbar, QObject::tr("Show St&atusbar"), r, s, p, true));
}
template<typename Receiver, typename Func>
QAction* copy(const Receiver* r, Func s, QObject* p) { return make(Copy, QObject::tr("&Copy"), r, s, p); }
inline QAction* copy(QObject* parent) {
    auto* action = new QAction(QIcon::fromTheme(QStringLiteral("edit-copy")), QObject::tr("&Copy"), parent);
    action->setObjectName(QLatin1String(name(Copy)));
    action->setShortcut(QKeySequence::Copy);
    return action;
}
}

class KXMLGUIBuilder {
public:
    explicit KXMLGUIBuilder(QWidget* widget = nullptr) : m_widget(widget) {}
    virtual ~KXMLGUIBuilder() = default;
    QWidget* widget() const { return m_widget; }
private:
    QWidget* m_widget = nullptr;
};

class KXMLGUIClient {
public:
    KXMLGUIClient() = default;
    explicit KXMLGUIClient(KXMLGUIClient* parent) : m_parent(parent) {}
    virtual ~KXMLGUIClient();
    KActionCollection* actionCollection() const;
    QAction* action(const char* name) const { return name ? actionCollection()->action(QString::fromUtf8(name)) : nullptr; }
    QAction* action(const QString& name) const { return actionCollection()->action(name); }
    void setXMLFile(const QString& file, bool merge = false, bool setXMLDoc = true);
    QString xmlFile() const { return m_xmlFile; }
    QString localXMLFile() const { return m_xmlFile; }
    void setComponentName(const QString& name, const QString& = QString()) { if (actionCollection()) actionCollection()->setComponentName(name); }
    KXMLGUIFactory* factory() const { return m_factory; }
    void setFactory(KXMLGUIFactory* factory) { m_factory = factory; }
    void plugActionList(const QString&, const QList<QAction*>&) {}
    void unplugActionList(const QString&) {}
    QString domDocument() const { return QString(); }
protected:
    QString findXmlFile(const QString& file) const;
private:
    mutable KActionCollection* m_collection = nullptr;
    KXMLGUIClient* m_parent = nullptr;
    KXMLGUIFactory* m_factory = nullptr;
    QString m_xmlFile;
    bool m_merge = false;
};

class KXMLGUIFactory : public QObject {
    Q_OBJECT
public:
    explicit KXMLGUIFactory(KXMLGUIBuilder* builder, QObject* parent = nullptr);
    void addClient(KXMLGUIClient* client);
    void removeClient(KXMLGUIClient* client);
    void refreshActionProperties() {}
    void rebuild();
    QWidget* container(const QString& name, KXMLGUIClient* client = nullptr, bool useTagName = false) {
        Q_UNUSED(client);
        Q_UNUSED(useTagName);
        if (auto* existing = findChild<QMenu*>(name))
            return existing;
        auto* menu = new QMenu;
        menu->setObjectName(name);
        menu->setTitle(name);
        // QT_NO_KEYWORDS makes QMenu::setParent the QWidget overload. The
        // factory is a QObject, so parent through QObject.
        menu->QObject::setParent(this);
        return menu;
    }
    KXMLGUIBuilder* builder() const { return m_builder; }
private:
    KXMLGUIBuilder* m_builder = nullptr;
    QList<KXMLGUIClient*> m_clients;
};

class KMainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit KMainWindow(QWidget* parent = nullptr, Qt::WindowFlags flags = Qt::WindowFlags());
    ~KMainWindow() override;
    static QList<KMainWindow*> memberList();
    virtual bool queryClose() { return true; }
    void setAutoSaveSettings(const QString& group = QStringLiteral("MainWindow"), bool state = true);
    void applyMainWindowSettings(const KConfigGroup& group);
    void saveMainWindowSettings(KConfigGroup& group);
    bool hasMenuBar() const { return menuBar(); }
    KToolBar* toolBar(const QString& name = QStringLiteral("mainToolBar"));
    void setCaption(const QString& caption, bool modified = false) {
        setWindowTitle(caption);
        setWindowModified(modified);
    }
protected:
    void closeEvent(QCloseEvent* event) override;
private:
    QString m_autoSaveGroup;
    bool m_autoSave = false;
    static QList<KMainWindow*> s_members;
};

class KXmlGuiWindow : public KMainWindow, public KXMLGUIBuilder, public KXMLGUIClient {
    Q_OBJECT
public:
    enum StandardWindowOption { ToolBar = 1, Keys = 2, StatusBar = 4, Save = 8, Create = 16, Default = ToolBar | Keys | StatusBar | Save | Create };
    Q_DECLARE_FLAGS(StandardWindowOptions, StandardWindowOption)
    explicit KXmlGuiWindow(QWidget* parent = nullptr, Qt::WindowFlags flags = Qt::WindowFlags());
    ~KXmlGuiWindow() override;
    void setupGUI(StandardWindowOptions options = Default, const QString& xmlfile = QString());
    void createGUI(const QString& xmlfile = QString());
    void setStandardToolBarMenuEnabled(bool) {}
    KXMLGUIFactory* guiFactory() const { return m_guiFactory; }
    void rebuildGui();
private:
    KXMLGUIFactory* m_guiFactory = nullptr;
};
Q_DECLARE_OPERATORS_FOR_FLAGS(KXmlGuiWindow::StandardWindowOptions)

class KPluginMetaData {
public:
    KPluginMetaData() = default;
    KPluginMetaData(const QString& fileName, const QJsonObject& meta);
    static QList<KPluginMetaData> findPlugins(const QString& directory);
    static QList<KPluginMetaData> findPlugins(const QString& directory, const std::function<bool(const KPluginMetaData&)>& filter);
    bool isValid() const { return !m_file.isEmpty(); }
    QString fileName() const { return m_file; }
    QString pluginId() const;
    QString name() const;
    QString description() const;
    QString iconName() const;
    QJsonObject rawData() const { return m_meta; }
    QString value(const QString& key, const QString& def = QString()) const;
    bool isEnabled(const KConfigGroup& group) const;
private:
    QJsonObject pluginObject() const { return m_meta.value(QStringLiteral("KPlugin")).toObject(); }
    QString m_file;
    QJsonObject m_meta;
};

#define KPLUGINFACTORY_IID "org.kde.KPluginFactory"

class KPluginFactory : public QObject {
    Q_OBJECT
public:
    explicit KPluginFactory(QObject* parent = nullptr) : QObject(parent) {}
    struct Result {
        KPluginFactory* plugin = nullptr;
        QString errorText;
        operator bool() const { return plugin != nullptr; }
    };
    static Result loadFactory(const KPluginMetaData& data);
    void setMetaData(const KPluginMetaData& data) { m_meta = data; }
    KPluginMetaData metaData() const { return m_meta; }

    template<typename T>
    void registerPlugin() {
        Creator creator;
        creator.make = [](QWidget* widget, QObject* parent, const QVariantList& args, const KPluginMetaData& meta) -> QObject* {
            return kf6MakePlugin<T>(widget, parent, args, meta);
        };
        m_creators.append(creator);
    }
    template<typename T>
    T* create(QWidget* parentWidget, QObject* parent, const QVariantList& args) {
        QObject* p = parent ? parent : static_cast<QObject*>(parentWidget);
        for (const Creator& creator : m_creators) {
            QObject* object = creator.make(parentWidget, p, args, m_meta);
            if (!object)
                continue;
            if (auto* typed = qobject_cast<T*>(object))
                return typed;
            delete object;
        }
        return nullptr;
    }
    template<typename T>
    T* create(QObject* parent, const QVariantList& args = QVariantList()) {
        return create<T>(qobject_cast<QWidget*>(parent), parent, args);
    }

    template<typename T>
    struct InstantiateResult {
        T* plugin = nullptr;
        QString errorText;
        operator bool() const { return plugin != nullptr; }
    };
    template<typename T>
    static InstantiateResult<T> instantiatePlugin(const KPluginMetaData& data, QObject* parent = nullptr, const QVariantList& args = QVariantList()) {
        InstantiateResult<T> result;
        const Result loaded = loadFactory(data);
        if (!loaded.plugin) {
            result.errorText = loaded.errorText.isEmpty() ? QStringLiteral("plugin failed") : loaded.errorText;
            return result;
        }
        result.plugin = loaded.plugin->create<T>(parent, args);
        if (!result.plugin)
            result.errorText = QStringLiteral("could not create plugin");
        return result;
    }

private:
    struct Creator {
        QObject* (*make)(QWidget*, QObject*, const QVariantList&, const KPluginMetaData&);
    };
    template<typename T>
    static QObject* kf6MakePlugin(QWidget* widget, QObject* parent, const QVariantList& args, const KPluginMetaData& meta) {
        QObject* p = parent ? parent : static_cast<QObject*>(widget);
        if constexpr (std::is_constructible_v<T, QObject*, const KPluginMetaData&, const QVariantList&>)
            return new T(p, meta, args);
        else if constexpr (std::is_constructible_v<T, QWidget*, QObject*, const QVariantList&>)
            return new T(widget, parent, args);
        else if constexpr (std::is_constructible_v<T, QObject*, const QVariantList&>)
            return new T(p, args);
        else if constexpr (std::is_constructible_v<T, QObject*>)
            return new T(p);
        else if constexpr (std::is_default_constructible_v<T>)
            return new T();
        else
            return nullptr;
    }
    QList<Creator> m_creators;
    KPluginMetaData m_meta;
};
Q_DECLARE_INTERFACE(KPluginFactory, KPLUGINFACTORY_IID)

#define K_PLUGIN_FACTORY_WITH_JSON(name, jsonFile, ...) \
    class name : public KPluginFactory { \
        Q_OBJECT \
        Q_PLUGIN_METADATA(IID KPLUGINFACTORY_IID FILE jsonFile) \
        Q_INTERFACES(KPluginFactory) \
    public: \
        explicit name() { __VA_ARGS__ } \
        ~name() override = default; \
    };

#define K_PLUGIN_CLASS_WITH_JSON(classname, jsonFile) \
    K_PLUGIN_FACTORY_WITH_JSON(classname##Factory, jsonFile, registerPlugin<classname>();)

#define K_PLUGIN_CLASS(classname) \
    class classname##Factory : public KPluginFactory { \
        Q_OBJECT \
        Q_PLUGIN_METADATA(IID KPLUGINFACTORY_IID) \
        Q_INTERFACES(KPluginFactory) \
    public: \
        explicit classname##Factory() { registerPlugin<classname>(); } \
        ~classname##Factory() override = default; \
    };

#define K_PLUGIN_FACTORY_DECLARATION(name) class name;
#define K_PLUGIN_FACTORY_DEFINITION(name, ...)

class KJsonUtils {
public:
    static QString readTranslatedString(const QJsonObject& object, const QString& key) {
        const QString localized = object.value(key).toString();
        return localized;
    }
};

class KBackup {
public:
    static bool simpleBackupFile(const QString& filename, const QString& backupDir = QString(), const QString& backupExtension = QStringLiteral("~"));
    static bool numberedBackupFile(const QString& filename, const QString& backupDir = QString(), const QString& backupExtension = QStringLiteral("~"), uint maxBackups = 10);
};

class KCompressionDevice : public QIODevice {
    Q_OBJECT
public:
    enum CompressionType { None = 0, GZip = 1, BZip2 = 2, Xz = 3 };
    KCompressionDevice(const QString& fileName, CompressionType type);
    KCompressionDevice(QIODevice* device, bool autoDelete, CompressionType type);
    ~KCompressionDevice() override;
    bool open(OpenMode mode) override;
    void close() override;
    bool isSequential() const override { return false; }
    qint64 size() const override { return m_buf.size(); }
    qint64 pos() const override { return m_pos; }
    qint64 at() const { return m_pos; }
    bool seek(qint64 pos) override;
protected:
    qint64 readData(char* data, qint64 maxSize) override;
    qint64 writeData(const char* data, qint64 maxSize) override;
private:
    QIODevice* m_device = nullptr;
    bool m_ownsDevice = false;
    bool m_autoDelete = false;
    CompressionType m_type = None;
    QByteArray m_buf;
    qint64 m_pos = 0;
};

class KJob : public QObject {
    Q_OBJECT
public:
    enum { NoError = 0, UserDefinedError = 100 };
    explicit KJob(QObject* parent = nullptr) : QObject(parent) {}
    int error() const { return m_error; }
    QString errorString() const { return m_errorText; }
    QString errorText() const { return m_errorText; }
    void setError(int error) { m_error = error; }
    void setErrorText(const QString& text) { m_errorText = text; }
    virtual void start() = 0;
    bool exec();
    void kill() { setError(1); setErrorText(QStringLiteral("killed")); Q_EMIT result(this); }
    void emitResult() { Q_EMIT result(this); Q_EMIT finished(this); }
Q_SIGNALS:
    void result(KJob* job);
    void finished(KJob* job);
protected:
private:
    int m_error = 0;
    QString m_errorText;
};

class KJobUiDelegate;
namespace KIO {
enum JobFlag { DefaultFlags = 0, Overwrite = 1, HideProgressInfo = 2, Resume = 4, Reload = 8 };
Q_DECLARE_FLAGS(JobFlags, JobFlag)
enum StatDetail { StatNoDetails = 0, StatBasic = 1 };

class Job : public KJob {
    Q_OBJECT
public:
    explicit Job(QObject* parent = nullptr) : KJob(parent) {}
    QUrl url() const { return m_url; }
    void setUrl(const QUrl& url) { m_url = url; }
private:
    QUrl m_url;
};

class UDSEntry {
public:
    bool isDir() const { return m_dir; }
    bool isLink() const { return false; }
    QString stringValue(int) const { return m_path; }
    void setDir(bool dir) { m_dir = dir; }
    void setPath(const QString& path) { m_path = path; }
private:
    bool m_dir = false;
    QString m_path;
};

class StatJob : public Job {
    Q_OBJECT
public:
    enum StatSide { SourceSide = 0, DestinationSide = 1 };
    void start() override;
    UDSEntry statResult() const { return m_entry; }
    void setEntry(const UDSEntry& entry) { m_entry = entry; }
private:
    UDSEntry m_entry;
};

class StoredTransferJob : public Job {
    Q_OBJECT
public:
    void start() override;
    QByteArray data() const { return m_data; }
    void setData(const QByteArray& data) { m_data = data; }
    void setPut(bool put) { m_put = put; }
private:
    QByteArray m_data;
    bool m_put = false;
};

class TransferJob : public StoredTransferJob {
    Q_OBJECT
public:
    using StoredTransferJob::StoredTransferJob;
};

class FileCopyJob : public Job {
    Q_OBJECT
public:
    void start() override { emitResult(); }
};

class CopyJob : public FileCopyJob {
    Q_OBJECT
public:
    using FileCopyJob::FileCopyJob;
};

class FavIconRequestJob : public Job {
    Q_OBJECT
public:
    explicit FavIconRequestJob(const QUrl& url, JobFlags flags = DefaultFlags, QObject* parent = nullptr) : Job(parent) { setUrl(url); Q_UNUSED(flags); }
    void start() override { setError(1); setErrorText(QStringLiteral("no favicon")); emitResult(); }
    QIcon icon() const { return {}; }
    QString iconFile() const { return {}; }
};

class CommandLauncherJob : public Job {
    Q_OBJECT
public:
    CommandLauncherJob(const QString& command, QObject* parent = nullptr);
    void start() override;
    void setWorkingDirectory(const QString& dir) { m_dir = dir; }
    void setUiDelegate(KJobUiDelegate* delegate);
private:
    QString m_command;
    QString m_dir;
};

StatJob* stat(const QUrl& url, StatJob::StatSide side = StatJob::SourceSide, int details = StatNoDetails);
StatJob* statDetails(const QUrl& url, StatJob::StatSide side, int details);
StoredTransferJob* storedGet(const QUrl& url, JobFlags flags = DefaultFlags);
StoredTransferJob* storedPut(const QByteArray& data, const QUrl& url, JobFlags flags = DefaultFlags);
FileCopyJob* file_copy(const QUrl& src, const QUrl& dest, JobFlags flags = DefaultFlags);
inline FileCopyJob* file_copy(const QUrl& src, const QUrl& dest, int, JobFlags flags) { return file_copy(src, dest, flags); }
inline StoredTransferJob* storedPut(const QByteArray& data, const QUrl& url, int, JobFlags flags) { return storedPut(data, url, flags); }
CopyJob* copy(const QUrl& src, const QUrl& dest, JobFlags flags = DefaultFlags);
TransferJob* http_post(const QUrl& url, const QByteArray& data, JobFlags flags = DefaultFlags);
}
Q_DECLARE_OPERATORS_FOR_FLAGS(KIO::JobFlags)

class KJobWidgets {
public:
    static void setWindow(KJob*, QWidget*) {}
};
class KJobUiDelegate : public QObject {
    Q_OBJECT
public:
    enum Flag { AutoHandlingEnabled = 1 };
    explicit KJobUiDelegate(QObject* parent = nullptr) : QObject(parent) {}
    KJobUiDelegate(Flag, QWidget* window, QObject* parent = nullptr) : QObject(parent) { Q_UNUSED(window); }
};
class KDialogJobUiDelegate : public KJobUiDelegate {
    Q_OBJECT
public:
    using KJobUiDelegate::KJobUiDelegate;
};
inline void KIO::CommandLauncherJob::setUiDelegate(KJobUiDelegate* delegate) {
    if (delegate)
        delegate->QObject::setParent(this);
}

class KProtocolManager {
public:
    static QString defaultUserAgent() { return QStringLiteral("KMyMoney"); }
    static QString userAgentForHost(const QString&) { return defaultUserAgent(); }
};

class KRecentDirs {
public:
    static QString dir(const QString& key) { return QDir::homePath(); Q_UNUSED(key); }
    static void add(const QString&, const QString&) {}
};

class KWindowConfig {
public:
    static void restoreWindowSize(QWindow* window, const KConfigGroup& group);
    static void saveWindowSize(QWindow* window, KConfigGroup& group);
};

class KProcess : public QProcess {
    Q_OBJECT
public:
    explicit KProcess(QObject* parent = nullptr) : QProcess(parent) {}
    void setProgram(const QString& exe, const QStringList& args = QStringList()) { QProcess::setProgram(exe); QProcess::setArguments(args); }
    void clearProgram() { QProcess::setProgram(QString()); QProcess::setArguments({}); }
    KProcess& operator<<(const QString& arg) { QStringList a = arguments(); a << arg; setArguments(a); return *this; }
};

class KLineEdit : public QLineEdit {
    Q_OBJECT
public:
    explicit KLineEdit(QWidget* parent = nullptr) : QLineEdit(parent) { init(); }
    explicit KLineEdit(const QString& text, QWidget* parent = nullptr) : QLineEdit(text, parent) { init(); }
    void setTrapReturnKey(bool) {}
    void setSqueezedTextEnabled(bool) {}
    void setClearButtonEnabled(bool on) { QLineEdit::setClearButtonEnabled(on); }
Q_SIGNALS:
    void returnKeyPressed(const QString& text);
private:
    void init() {
        connect(this, &QLineEdit::returnPressed, this, [this] { Q_EMIT returnKeyPressed(text()); });
    }
};

class KComboBox : public QComboBox {
    Q_OBJECT
public:
    explicit KComboBox(QWidget* parent = nullptr) : QComboBox(parent) {}
    explicit KComboBox(bool rw, QWidget* parent = nullptr) : QComboBox(parent) { setEditable(rw); }
    void setTrapReturnKey(bool) {}
    void setCurrentItem(int index) { setCurrentIndex(index); }
    virtual void makeCompletion(const QString&) {}
    void setCompletedText(const QString& text) { if (lineEdit()) lineEdit()->setText(text); else setEditText(text); }
    bool contains(const QString& text) const { return findText(text) >= 0; }
    void setCurrentItem(const char* text) {
        if (!text) {
            setCurrentIndex(-1);
            return;
        }
        setCurrentItem(QString::fromUtf8(text), false);
    }
    void setCurrentItem(const QString& text, bool insert = false, int index = -1) {
        int found = findText(text);
        if (found < 0 && insert) {
            if (index < 0 || index > count())
                addItem(text);
            else
                insertItem(index, text);
            found = findText(text);
        }
        if (found >= 0)
            setCurrentIndex(found);
    }
};

class KTextEdit : public QTextEdit {
    Q_OBJECT
public:
    explicit KTextEdit(QWidget* parent = nullptr) : QTextEdit(parent) {}
    explicit KTextEdit(const QString& text, QWidget* parent = nullptr) : QTextEdit(text, parent) {}
    void setCheckSpellingEnabled(bool) {}
    virtual void setReadOnly(bool readOnly) { QTextEdit::setReadOnly(readOnly); }
};

class KLed : public QWidget {
    Q_OBJECT
public:
    enum State { Off = 0, On = 1 };
    enum Shape { Rectangular, Circular };
    explicit KLed(QWidget* parent = nullptr);
    explicit KLed(const QColor& color, QWidget* parent = nullptr);
    void setState(State state) { m_state = state; update(); }
    State state() const { return m_state; }
    void setColor(const QColor& color) { m_color = color; update(); }
    void setShape(Shape) {}
    enum Look { Flat = 0, Sunken = 1, Raised = 2 };
    void setLook(Look) {}
protected:
    void paintEvent(QPaintEvent*) override;
private:
    State m_state = Off;
    QColor m_color = Qt::green;
};

class KUrlRequester : public QWidget {
    Q_OBJECT
public:
    explicit KUrlRequester(QWidget* parent = nullptr);
    explicit KUrlRequester(const QUrl& url, QWidget* parent = nullptr);
    QString text() const { return m_edit->text(); }
    void setText(const QString& text) { m_edit->setText(text); }
    QUrl url() const { return QUrl::fromUserInput(m_edit->text()); }
    void setUrl(const QUrl& url) { m_edit->setText(url.toString()); }
    KLineEdit* lineEdit() const { return m_edit; }
    void setMode(int) {}
    void setFilter(const QString& filter) { m_filter = filter; }
    void setNameFilter(const QString& filter) { m_filter = filter; }
    void setPlaceholderText(const QString& text) { m_edit->setPlaceholderText(text); }
    void clear() { if (m_edit) m_edit->clear(); }
Q_SIGNALS:
    void textChanged(const QString& text);
    void urlSelected(const QUrl& url);
    void returnPressed(const QString& text);
private:
    KLineEdit* m_edit = nullptr;
    QString m_filter;
};

class KPasswordDialog : public QDialog {
    Q_OBJECT
public:
    enum Options { NoFlags = 0, ShowUsernameLine = 1, ShowKeepCheckBox = 2 };
    explicit KPasswordDialog(QWidget* parent = nullptr, Options options = NoFlags);
    void setPrompt(const QString& prompt);
    QString password() const;
    QString username() const { return m_user ? m_user->text() : QString(); }
private:
    QLineEdit* m_pass = nullptr;
    QLineEdit* m_user = nullptr;
};

class KDateComboBox : public QComboBox {
    Q_OBJECT
public:
    enum Option { EditDate = 1, SelectDate = 2, DatePicker = 4, WarnOnInvalid = 8 };
    Q_DECLARE_FLAGS(Options, Option)
    explicit KDateComboBox(QWidget* parent = nullptr) : QComboBox(parent) {
        setEditable(true);
        if (lineEdit()) {
            connect(lineEdit(), &QLineEdit::editingFinished, this, [this] {
                const QDate entered = date();
                Q_EMIT dateChanged(entered);
                Q_EMIT dateEntered(entered);
            });
        }
    }
    QDate date() const { return QDate::fromString(currentText(), Qt::ISODate); }
    void setDate(const QDate& date) {
        setEditText(date.toString(Qt::ISODate));
        Q_EMIT dateChanged(date);
    }
    void setOptions(Options options) { m_options = options; }
    Options options() const { return m_options; }
    bool isNull() const { return currentText().trimmed().isEmpty(); }
Q_SIGNALS:
    void dateChanged(const QDate& date);
    void dateEntered(const QDate& date);
private:
    Options m_options;
};
Q_DECLARE_OPERATORS_FOR_FLAGS(KDateComboBox::Options)

class KEditListWidget : public QWidget {
    Q_OBJECT
public:
    enum Button { Add = 1, Remove = 2, Edit = 4, UpDown = 8, All = Add | Remove | Edit | UpDown };
    Q_DECLARE_FLAGS(Buttons, Button)
    explicit KEditListWidget(QWidget* parent = nullptr) : QWidget(parent), m_list(new QListWidget(this)), m_edit(new QLineEdit(this)), m_add(new QPushButton(QStringLiteral("Add"), this)), m_remove(new QPushButton(QStringLiteral("Remove"), this)) {
        auto* lay = new QVBoxLayout(this);
        lay->addWidget(m_edit);
        auto* row = new QHBoxLayout;
        row->addWidget(m_add);
        row->addWidget(m_remove);
        lay->addLayout(row);
        lay->addWidget(m_list);
        connect(m_add, &QPushButton::clicked, this, [this] {
            const QString text = m_edit->text();
            if (text.isEmpty()) return;
            m_list->addItem(text);
            m_edit->clear();
            Q_EMIT added(text);
            Q_EMIT changed();
        });
        connect(m_remove, &QPushButton::clicked, this, [this] {
            QListWidgetItem* item = m_list->currentItem();
            if (!item) return;
            const QString text = item->text();
            delete item;
            Q_EMIT removed(text);
            Q_EMIT changed();
        });
    }
    void setButtons(Buttons) {}
    void setTitle(const QString& title) { m_title = title; }
    QString title() const { return m_title; }
    QStringList items() const {
        QStringList out;
        for (int i = 0; i < m_list->count(); ++i) out << m_list->item(i)->text();
        return out;
    }
    void clear() { m_list->clear(); }
    void insertStringList(const QStringList& list) { m_list->addItems(list); }
    QString currentText() const { QListWidgetItem* item = m_list->currentItem(); return item ? item->text() : QString(); }
    QPushButton* addButton() const { return m_add; }
    QPushButton* removeButton() const { return m_remove; }
Q_SIGNALS:
    void changed();
    void added(const QString& text);
    void removed(const QString& text);
private:
    QListWidget* m_list = nullptr;
    QLineEdit* m_edit = nullptr;
    QPushButton* m_add = nullptr;
    QPushButton* m_remove = nullptr;
    QString m_title;
};
Q_DECLARE_OPERATORS_FOR_FLAGS(KEditListWidget::Buttons)

class KColorButton : public QPushButton {
    Q_OBJECT
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY changed)
public:
    explicit KColorButton(QWidget* parent = nullptr) : QPushButton(parent) {}
    QColor color() const { return m_color; }
    void setColor(const QColor& color) { m_color = color; Q_EMIT changed(color); }
Q_SIGNALS:
    void changed(const QColor& color);
private:
    QColor m_color;
};

class KFontRequester : public QWidget {
    Q_OBJECT
    Q_PROPERTY(QFont font READ font WRITE setFont)
public:
    explicit KFontRequester(QWidget* parent = nullptr) : QWidget(parent) {}
    QFont font() const { return m_font; }
    void setFont(const QFont& font) { m_font = font; QWidget::setFont(font); }
private:
    QFont m_font;
};

class KPasswordLineEdit : public QWidget {
public:
    explicit KPasswordLineEdit(QWidget* parent = nullptr) : QWidget(parent), m_edit(new QLineEdit(this)) { m_edit->setEchoMode(QLineEdit::Password); }
    void setPassword(const QString& text) { m_edit->setText(text); }
    QString password() const { return m_edit->text(); }
    void setShowClearButton(bool) {}
    QLineEdit* lineEdit() const { return m_edit; }
private:
    QLineEdit* m_edit = nullptr;
};

class KMessageWidget : public QFrame {
    Q_OBJECT
public:
    enum MessageType { Positive, Information, Warning, Error };
    explicit KMessageWidget(QWidget* parent = nullptr);
    explicit KMessageWidget(const QString& text, QWidget* parent = nullptr);
    void setText(const QString& text);
    QString text() const;
    void setMessageType(MessageType) {}
    void setCloseButtonVisible(bool) {}
    void setWordWrap(bool) {}
    void animatedShow() { show(); }
    void animatedHide() { hide(); }
    bool isShowAnimationRunning() const { return false; }
    bool isHideAnimationRunning() const { return false; }
Q_SIGNALS:
    void linkActivated(const QString& link);
private:
    QLabel* m_label = nullptr;
};

class KTitleWidget : public QWidget {
    Q_OBJECT
public:
    explicit KTitleWidget(QWidget* parent = nullptr);
    void setText(const QString& text);
    void setComment(const QString& comment);
    void setIcon(const QIcon& icon);
private:
    QLabel* m_title = nullptr;
    QLabel* m_comment = nullptr;
};

class KPageWidgetItem : public QObject {
    Q_OBJECT
public:
    KPageWidgetItem(QWidget* widget, const QString& name = QString());
    ~KPageWidgetItem() override;
    QWidget* widget() const { return m_widget; }
    void setName(const QString& name);
    QString name() const { return m_name; }
    void setHeader(const QString& header) { m_header = header; }
    QString header() const { return m_header; }
    void setIcon(const QIcon& icon) { m_icon = icon; }
    QIcon icon() const { return m_icon; }
    bool isEnabled() const { return m_enabled; }
public Q_SLOTS:
    void setEnabled(bool enabled);
Q_SIGNALS:
    void changed();
private:
    QWidget* m_widget = nullptr;
    QString m_name;
    QString m_header;
    QIcon m_icon;
    bool m_enabled = true;
};

class KPageWidgetModel : public QAbstractListModel {
    Q_OBJECT
public:
    explicit KPageWidgetModel(QObject* parent = nullptr) : QAbstractListModel(parent) {}
    int rowCount(const QModelIndex& parent = QModelIndex()) const override { return parent.isValid() ? 0 : m_items.size(); }
    QVariant data(const QModelIndex& index, int role) const override;
    KPageWidgetItem* addPage(KPageWidgetItem* item);
    KPageWidgetItem* addPage(QWidget* widget, const QString& name) {
        return addPage(new KPageWidgetItem(widget, name));
    }
    KPageWidgetItem* insertPage(KPageWidgetItem* before, QWidget* widget, const QString& name) {
        auto* item = new KPageWidgetItem(widget, name);
        int row = m_items.indexOf(before);
        if (row < 0)
            row = m_items.size();
        beginInsertRows({}, row, row);
        m_items.insert(row, item);
        endInsertRows();
        return item;
    }
    void removePage(KPageWidgetItem* item) {
        const int row = m_items.indexOf(item);
        if (row < 0)
            return;
        beginRemoveRows({}, row, row);
        m_items.removeAt(row);
        endRemoveRows();
    }
    QList<KPageWidgetItem*> items() const { return m_items; }
private:
    QList<KPageWidgetItem*> m_items;
};

class KPageWidget : public QWidget {
    Q_OBJECT
public:
    enum FaceType { Auto, Plain, List, Tree, Tabbed, FlatList };
    explicit KPageWidget(QWidget* parent = nullptr);
    KPageWidgetItem* addPage(QWidget* widget, const QString& name);
    void addPage(KPageWidgetItem* item);
    KPageWidgetItem* currentPage() const;
    void setCurrentPage(KPageWidgetItem* item);
    void setFaceType(FaceType face) {
        setProperty("_kf6_face", int(face));
        if (m_list)
            m_list->setVisible(face != Tabbed && face != Plain);
    }
    FaceType faceType() const {
        const QVariant stored = property("_kf6_face");
        return stored.isValid() ? FaceType(stored.toInt()) : List;
    }
    void setModel(KPageWidgetModel* model) {
        m_model = model;
        if (!m_list || !m_stack)
            return;
        m_list->clear();
        while (m_stack->count() > 0)
            m_stack->removeWidget(m_stack->widget(0));
        if (!model)
            return;
        for (KPageWidgetItem* item : model->items()) {
            if (!item || !item->widget())
                continue;
            m_stack->addWidget(item->widget());
            auto* row = new QListWidgetItem(item->icon(), item->name());
            row->setFlags(item->isEnabled() ? row->flags() : row->flags() & ~Qt::ItemIsEnabled);
            m_list->addItem(row);
        }
        if (m_list->count() > 0)
            m_list->setCurrentRow(0);
    }
    virtual bool showPageHeader() const { return false; }
    KPageWidgetModel* model() const { return m_model; }
Q_SIGNALS:
    void currentPageChanged(KPageWidgetItem* current, KPageWidgetItem* before);
private:
    KPageWidgetModel* m_model = nullptr;
    QListWidget* m_list = nullptr;
    QStackedWidget* m_stack = nullptr;
};
using KPageView = KPageWidget;

class KDescendantsProxyModel : public QAbstractProxyModel {
    Q_OBJECT
public:
    explicit KDescendantsProxyModel(QObject* parent = nullptr);
    void setSourceModel(QAbstractItemModel* source) override;
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QModelIndex index(int row, int column, const QModelIndex& parent = QModelIndex()) const override;
    QModelIndex parent(const QModelIndex&) const override { return {}; }
    QModelIndex mapToSource(const QModelIndex& proxy) const override;
    QModelIndex mapFromSource(const QModelIndex& source) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
private:
    void rebuild();
    QList<QPersistentModelIndex> m_rows;
};

class KExtraColumnsProxyModel : public QIdentityProxyModel {
    Q_OBJECT
public:
    explicit KExtraColumnsProxyModel(QObject* parent = nullptr);
    void appendColumn(const QString& header);
    int proxyColumnForExtraColumn(int extraColumn) const {
        const int sourceCols = sourceModel() ? sourceModel()->columnCount() : 0;
        return sourceCols + extraColumn;
    }
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QModelIndex index(int row, int column, const QModelIndex& parent = QModelIndex()) const override;
    QModelIndex mapToSource(const QModelIndex& proxy) const override;
protected:
    virtual QVariant extraColumnData(const QModelIndex& parent, int row, int extraColumn, int role = Qt::DisplayRole) const;
private:
    QStringList m_headers;
    int sourceColumns(const QModelIndex& parent) const;
};

namespace Sonnet {
class Highlighter : public QSyntaxHighlighter {
    Q_OBJECT
public:
    explicit Highlighter(QTextEdit* parent);
    explicit Highlighter(QTextDocument* document) : QSyntaxHighlighter(document) {}
protected:
    void highlightBlock(const QString&) override {}
};
}

class KCoreConfigSkeleton;

class KCModule : public QWidget {
    Q_OBJECT
public:
    enum Button {
        NoAdditionalButton = 0,
        Help = 1,
        Default = 2,
        Apply = 4
    };
    explicit KCModule(QObject* parent);
    explicit KCModule(QWidget* parent = nullptr);
    ~KCModule() override = default;
    virtual void load() {}
    virtual void save() {}
    virtual void defaults() {}
    void setButtons(int) {}
    void addConfig(KCoreConfigSkeleton*, QWidget*) {}
    QWidget* widget() { return this; }
Q_SIGNALS:
    void changed(bool state);
};

class KCoreConfigSkeleton : public QObject {
    Q_OBJECT
public:
    explicit KCoreConfigSkeleton(QObject* parent = nullptr) : QObject(parent) {}
    virtual void save() {}
    virtual void load() {}
    virtual void setDefaults() {}
};

class KConfigDialog : public QDialog {
    Q_OBJECT
public:
    KConfigDialog(QWidget* parent, const QString& name, KCoreConfigSkeleton* skeleton);
    static KConfigDialog* exists(const QString& name);
    KPageWidgetItem* addPage(QWidget* page, const QString& itemName, const QString& pixmapName = QString(), const QString& header = QString());
    KPageWidgetItem* addPage(QWidget* page, const QString& itemName, const QString& pixmapName, const QString& header, bool) {
        return addPage(page, itemName, pixmapName, header);
    }
    void setHelp(const QString&, const QString& = QString()) {}
    QPushButton* button(QDialogButtonBox::StandardButton which) {
        auto* box = findChild<QDialogButtonBox*>();
        if (!box)
            return nullptr;
        if (QPushButton* existing = box->button(which))
            return existing;
        return box->addButton(which);
    }
Q_SIGNALS:
    void settingsChanged(const QString& dialogName);
private:
    QString m_name;
    KPageWidget* m_pages = nullptr;
    static QHash<QString, KConfigDialog*> s_dialogs;
};

class KConfigDialogManager : public QObject {
    Q_OBJECT
public:
    KConfigDialogManager(QWidget* parent, KCoreConfigSkeleton* skeleton);
    void updateWidgets() {}
    void updateSettings() {}
};

class KPluginWidget : public QWidget {
    Q_OBJECT
public:
    explicit KPluginWidget(QWidget* parent = nullptr) : QWidget(parent) {}
    void setConfig(const KConfigGroup&) {}
    void addPlugins(const QList<KPluginMetaData>&, const QString& = QString()) {}
    void addPlugins(const QString&, const QString& = QString()) {}
    void load() {}
    void save() {}
    void defaults() {}
Q_SIGNALS:
    void changed(bool);
};

class KToolBar : public QToolBar {
    Q_OBJECT
public:
    explicit KToolBar(QWidget* parent = nullptr) : QToolBar(parent) {}
    explicit KToolBar(const QString& name, QWidget* parent = nullptr) : QToolBar(name, parent) { setObjectName(name); }
    void saveSettings(KConfigGroup&) {}
    void applySettings(const KConfigGroup&) {}
};
inline KToolBar* KMainWindow::toolBar(const QString& name) {
    if (auto* existing = findChild<KToolBar*>(name, Qt::FindDirectChildrenOnly))
        return existing;
    auto* bar = new KToolBar(name, this);
    addToolBar(bar);
    return bar;
}

class KListWidgetSearchLine : public KLineEdit {
    Q_OBJECT
public:
    explicit KListWidgetSearchLine(QWidget* parent = nullptr) : KLineEdit(parent) {}
};
class KTreeWidgetSearchLine : public KLineEdit {
    Q_OBJECT
public:
    explicit KTreeWidgetSearchLine(QWidget* parent = nullptr, QTreeWidget* tree = nullptr)
        : KLineEdit(parent), m_tree(tree) {
        connect(this, &QLineEdit::textChanged, this, [this](const QString& text) { updateSearch(text); });
    }
    void setTreeWidget(QTreeWidget* tree) { m_tree = tree; updateSearch(); }
    QTreeWidget* treeWidget() const { return m_tree; }
    void updateSearch(const QString& pattern = QString()) {
        if (!m_tree)
            return;
        const QString needle = pattern.isNull() ? text() : pattern;
        for (int i = 0; i < m_tree->topLevelItemCount(); ++i)
            filterItem(m_tree->topLevelItem(i), needle, false);
    }
private:
    static bool filterItem(QTreeWidgetItem* item, const QString& needle, bool parentMatch) {
        bool self = needle.isEmpty() || parentMatch;
        if (!self) {
            for (int c = 0; c < item->columnCount(); ++c) {
                if (item->text(c).contains(needle, Qt::CaseInsensitive)) {
                    self = true;
                    break;
                }
            }
        }
        bool childHit = false;
        for (int i = 0; i < item->childCount(); ++i)
            childHit = filterItem(item->child(i), needle, self) || childHit;
        item->setHidden(!(self || childHit));
        return self || childHit;
    }
    QTreeWidget* m_tree = nullptr;
};
class KTreeWidgetSearchLineWidget : public QWidget {
    Q_OBJECT
public:
    explicit KTreeWidgetSearchLineWidget(QWidget* parent = nullptr, QTreeWidget* tree = nullptr)
        : QWidget(parent), m_tree(tree) { createWidgets(); }
    KTreeWidgetSearchLine* searchLine() const { return m_searchLine; }
protected:
    virtual KTreeWidgetSearchLine* createSearchLine(QTreeWidget* tree) const {
        return new KTreeWidgetSearchLine(const_cast<KTreeWidgetSearchLineWidget*>(this), tree);
    }
    virtual void createWidgets() {
        m_searchLine = createSearchLine(m_tree);
        auto* label = new QLabel(QStringLiteral("S&earch:"), this);
        label->setBuddy(m_searchLine);
        auto* layout = new QHBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->addWidget(label);
        layout->addWidget(m_searchLine);
    }
private:
    QTreeWidget* m_tree = nullptr;
    KTreeWidgetSearchLine* m_searchLine = nullptr;
};

class KService {
public:
    using List = QList<KService>;
    QString name() const { return {}; }
    QString library() const { return {}; }
};
class KServiceTypeTrader {
public:
    static KServiceTypeTrader* self() { static KServiceTypeTrader s; return &s; }
    KService::List query(const QString&, const QString& = QString()) { return {}; }
};

namespace KFile {
enum Mode { File = 1, Directory = 2, ExistingOnly = 4, LocalOnly = 8 };
}

class KIconTheme {
public:
    static QString current() { return QStringLiteral("breeze"); }
    static void initTheme() {}
};

namespace KActivities {
class ResourceInstance : public QObject {
    Q_OBJECT
public:
    explicit ResourceInstance(QObject* parent = nullptr) : QObject(parent) {}
    void setUri(const QUrl&) {}
    void notifyFocusedIn() {}
    void notifyFocusedOut() {}
};
}

namespace KHolidays {
class HolidayRegion {
public:
    HolidayRegion() = default;
    explicit HolidayRegion(const QString&) {}
    bool isValid() const { return false; }
    QStringList holidays(const QDate&, const QDate&) const { return {}; }
};
class Holiday {
public:
    QString name() const { return {}; }
};
}

namespace KContacts {
class Addressee {
public:
    QString realName() const { return {}; }
    QString formattedName() const { return {}; }
    QString preferredEmail() const { return {}; }
};
}

namespace KIdentityManagement {
class Identity {
public:
    QString identityName() const { return {}; }
    QString fullName() const { return {}; }
    QString primaryEmailAddress() const { return {}; }
};
class IdentityManager {
public:
    IdentityManager(bool = true) {}
    Identity defaultIdentity() const { return {}; }
};
}
namespace KIdentityManagementCore {
using Identity = KIdentityManagement::Identity;
using IdentityManager = KIdentityManagement::IdentityManager;
}

class KUndoActions {
public:
    static QAction* createRedoAction(QUndoStack*, QObject*) { return nullptr; }
    static QAction* createUndoAction(QUndoStack*, QObject*) { return nullptr; }
};

/* Online quote types. Real network quotes are a later hole; the types exist so the book still opens. */
class AlkOnlineQuotesProfile;
class AlkOnlineQuotesProfileManager : public QObject {
    Q_OBJECT
public:
    static AlkOnlineQuotesProfileManager& instance();
    AlkOnlineQuotesProfile* profile(const QString& name) const;
    void addProfile(AlkOnlineQuotesProfile* profile);
    QStringList profileNames() const;
private:
    AlkOnlineQuotesProfileManager();
    QHash<QString, AlkOnlineQuotesProfile*> m_profiles;
};

class AlkOnlineQuotesProfile : public QObject {
    Q_OBJECT
public:
    enum class Type { None = 0, Alm, Script, KMyMoney5 };
    AlkOnlineQuotesProfile(const QString& name, Type type, const QString& ghns = QString(), QObject* parent = nullptr);
    QString name() const { return m_name; }
    Type type() const { return m_type; }
    bool typeIsSupported() const { return m_type == Type::KMyMoney5 || m_type == Type::None; }
    bool typeIsOperational() const { return typeIsSupported(); }
    void setKConfig(const KSharedConfigPtr&) {}
    QStringList quoteSources() const { return {}; }
private:
    QString m_name;
    Type m_type;
};

class AlkOnlineQuoteSource {
public:
    enum IdSelector { Symbol = 0, IdentificationNumber = 1, Name = 2 };
    enum DataFormat { HTML = 0, CSV = 1, JSON = 2 };
    AlkOnlineQuoteSource() = default;
    AlkOnlineQuoteSource(const QString& name, AlkOnlineQuotesProfile* profile);
    QString name() const { return m_name; }
    IdSelector idSelector() const { return Symbol; }
    bool requiresTwoIdentifier() const { return false; }
    bool supportsDateRange() const { return false; }
    DataFormat dataFormat() const { return HTML; }
private:
    QString m_name;
};

class AlkOnlineQuote : public QObject {
    Q_OBJECT
public:
    explicit AlkOnlineQuote(QObject* parent = nullptr) : QObject(parent) {}
    void setProfile(AlkOnlineQuotesProfile*) {}
    void setDateRange(const QDate&, const QDate&) {}
    void setUseSingleQuoteSignal(bool) {}
    void launch(const QString& symbol, const QString& id, const QString& source);
Q_SIGNALS:
    void status(const QString& message);
    void error(const QString& message);
    void failed(const QString& id, const QString& symbol);
    void quote(const QString& id, const QString& symbol, const QDate& date, const double& price);
};

class AlkOnlineQuotesWidget : public QWidget {
    Q_OBJECT
public:
    explicit AlkOnlineQuotesWidget(QWidget* parent = nullptr);
    QWidget* onlineQuotesWidget() const { return m_list; }
    QWidget* quoteDetailsWidget() const { return m_details; }
    void resetConfig() {}
private:
    QWidget* m_list = nullptr;
    QWidget* m_details = nullptr;
};
