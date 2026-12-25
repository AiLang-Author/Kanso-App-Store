#include <kf6qt.h>
#include <qt6keychain/keychain.h>

#include <QCloseEvent>
#include <QPluginLoader>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QDirIterator>
#include <QFileDialog>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPainter>
#include <QPushButton>
#include <QTemporaryFile>
#include <QXmlStreamReader>
#include <QVBoxLayout>
#include <zlib.h>

#include <QUndoStack>

namespace {
QString settingsFile(const QString& requested)
{
    if (!requested.isEmpty() && QFileInfo(requested).isAbsolute())
        return requested;
    const QString leaf = requested.isEmpty() ? QStringLiteral("kmymoney/kmymoneyrc") : requested;
    const QString base = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    QDir().mkpath(QFileInfo(base + QLatin1Char('/') + leaf).path());
    return base + QLatin1Char('/') + leaf;
}
}

QString kf6ConfigPath(const QString& fileName)
{
    return settingsFile(fileName);
}

KSharedConfig::KSharedConfig(const QString& file)
    : m_file(settingsFile(file))
    , m_settings(m_file, QSettings::IniFormat)
{
}

KSharedConfig::Ptr KSharedConfig::openConfig(const QString& fileName, OpenFlags, QStandardPaths::StandardLocation)
{
    static QHash<QString, Ptr> cache;
    const QString key = settingsFile(fileName);
    auto it = cache.find(key);
    if (it == cache.end() || it->isNull())
        it = cache.insert(key, Ptr(new KSharedConfig(fileName)));
    return it.value();
}

KConfigGroup KSharedConfig::group(const QString& name)
{
    return KConfigGroup(openConfig(m_file), name);
}

void KSharedConfig::sync() { m_settings.sync(); }

KConfigGroup::KConfigGroup(const KSharedConfigPtr& cfg, const QString& group) : m_cfg(cfg), m_group(group) {}
KConfigGroup::KConfigGroup(const KConfigGroup& parent, const QString& group)
    : m_cfg(parent.m_cfg), m_group(parent.m_group.isEmpty() ? group : parent.m_group + QLatin1Char('/') + group) {}
KConfigGroup::KConfigGroup(KSharedConfig* cfg, const QString& group)
    : m_cfg(cfg ? KSharedConfig::openConfig(cfg->name()) : KSharedConfigPtr()), m_group(group) {}

bool KConfigGroup::hasKey(const QString& key) const
{
    return m_cfg && m_cfg->settings().contains(m_group + QLatin1Char('/') + key);
}
void KConfigGroup::deleteEntry(const QString& key)
{
    if (m_cfg) m_cfg->settings().remove(m_group + QLatin1Char('/') + key);
}
void KConfigGroup::deleteGroup()
{
    if (!m_cfg) return;
    m_cfg->settings().beginGroup(m_group);
    m_cfg->settings().remove(QString());
    m_cfg->settings().endGroup();
}
void KConfigGroup::sync() { if (m_cfg) m_cfg->sync(); }
QStringList KConfigGroup::keyList() const
{
    if (!m_cfg) return {};
    m_cfg->settings().beginGroup(m_group);
    const QStringList keys = m_cfg->settings().childKeys();
    m_cfg->settings().endGroup();
    return keys;
}
QStringList KConfigGroup::groupList() const
{
    if (!m_cfg) return {};
    m_cfg->settings().beginGroup(m_group);
    const QStringList groups = m_cfg->settings().childGroups();
    m_cfg->settings().endGroup();
    return groups;
}

namespace KStandardGuiItem {
static KGuiItem item(const char* text) { return KGuiItem(QObject::tr(text)); }
KGuiItem ok() { return item("&OK"); }
KGuiItem cancel() { return item("&Cancel"); }
KGuiItem yes() { return item("&Yes"); }
KGuiItem no() { return item("&No"); }
KGuiItem cont() { return item("C&ontinue"); }
KGuiItem discard() { return item("&Discard"); }
KGuiItem save() { return item("&Save"); }
KGuiItem del() { return item("&Delete"); }
KGuiItem close() { return item("&Close"); }
KGuiItem reset() { return item("&Reset"); }
KGuiItem overwrite() { return item("&Overwrite"); }
KGuiItem remove() { return item("&Remove"); }
}

namespace {
int savedAnswer(const QString& name)
{
    if (name.isEmpty()) return 0;
    QSettings s(settingsFile(QString()), QSettings::IniFormat);
    return s.value(QStringLiteral("DontAsk/") + name, 0).toInt();
}
void storeAnswer(const QString& name, int code, QMessageBox& box)
{
    if (name.isEmpty()) return;
    auto* check = box.checkBox();
    if (check && check->isChecked()) {
        QSettings s(settingsFile(QString()), QSettings::IniFormat);
        s.setValue(QStringLiteral("DontAsk/") + name, code);
    }
}
QMessageBox::StandardButton ask(QWidget* parent, QMessageBox::Icon icon, const QString& title, const QString& text,
                                const KGuiItem& a, int aCode, const KGuiItem& b, int bCode, const KGuiItem* c, int cCode,
                                const QString& dontAsk, const QString& details = QString())
{
    const int remembered = savedAnswer(dontAsk);
    if (remembered) return static_cast<QMessageBox::StandardButton>(remembered == aCode ? QMessageBox::Yes : remembered == bCode ? QMessageBox::No : QMessageBox::Cancel);
    QMessageBox box(icon, title.isEmpty() ? QStringLiteral("KMyMoney") : title, text, QMessageBox::NoButton, parent);
    auto* ba = box.addButton(a.text().remove(QLatin1Char('&')), QMessageBox::YesRole);
    auto* bb = box.addButton(b.text().remove(QLatin1Char('&')), QMessageBox::NoRole);
    QPushButton* bc = nullptr;
    if (c) bc = box.addButton(c->text().remove(QLatin1Char('&')), QMessageBox::RejectRole);
    if (!details.isEmpty()) box.setDetailedText(details);
    if (!dontAsk.isEmpty()) box.setCheckBox(new QCheckBox(QObject::tr("Do not ask again")));
    box.exec();
    int code = aCode;
    if (box.clickedButton() == bb) code = bCode;
    else if (bc && box.clickedButton() == bc) code = cCode;
    storeAnswer(dontAsk, code, box);
    Q_UNUSED(ba);
    return static_cast<QMessageBox::StandardButton>(code);
}
}

namespace KMessageBox {
void error(QWidget* parent, const QString& text, const QString& title, Options) {
    QMessageBox::critical(parent, title.isEmpty() ? QStringLiteral("KMyMoney") : title, text);
}
void detailedError(QWidget* parent, const QString& text, const QString& details, const QString& title, Options) {
    QMessageBox box(QMessageBox::Critical, title.isEmpty() ? QStringLiteral("KMyMoney") : title, text, QMessageBox::Ok, parent);
    box.setDetailedText(details);
    box.exec();
}
void sorry(QWidget* parent, const QString& text, const QString& title, Options) { error(parent, text, title, Notify); }
void information(QWidget* parent, const QString& text, const QString& title, const QString& dontAsk, Options) {
    if (savedAnswer(dontAsk)) return;
    QMessageBox box(QMessageBox::Information, title.isEmpty() ? QStringLiteral("KMyMoney") : title, text, QMessageBox::Ok, parent);
    if (!dontAsk.isEmpty()) box.setCheckBox(new QCheckBox(QObject::tr("Do not show again")));
    box.exec();
    if (!dontAsk.isEmpty() && box.checkBox() && box.checkBox()->isChecked()) {
        QSettings s(settingsFile(QString()), QSettings::IniFormat);
        s.setValue(QStringLiteral("DontAsk/") + dontAsk, 1);
    }
}
void informationList(QWidget* parent, const QString& text, const QStringList& details, const QString& title, const QString& dontAsk, Options options) {
    information(parent, text + QLatin1String("\n\n") + details.join(QLatin1Char('\n')), title, dontAsk, options);
}
ButtonCode questionTwoActions(QWidget* parent, const QString& text, const QString& title, const KGuiItem& primary, const KGuiItem& secondary, const QString& dontAsk, Options) {
    return static_cast<ButtonCode>(ask(parent, QMessageBox::Question, title, text, primary, PrimaryAction, secondary, SecondaryAction, nullptr, Cancel, dontAsk));
}
ButtonCode questionTwoActionsCancel(QWidget* parent, const QString& text, const QString& title, const KGuiItem& primary, const KGuiItem& secondary, const KGuiItem& cancel, const QString& dontAsk, Options) {
    return static_cast<ButtonCode>(ask(parent, QMessageBox::Question, title, text, primary, PrimaryAction, secondary, SecondaryAction, &cancel, Cancel, dontAsk));
}
ButtonCode warningTwoActions(QWidget* parent, const QString& text, const QString& title, const KGuiItem& primary, const KGuiItem& secondary, const QString& dontAsk, Options) {
    return static_cast<ButtonCode>(ask(parent, QMessageBox::Warning, title, text, primary, PrimaryAction, secondary, SecondaryAction, nullptr, Cancel, dontAsk));
}
ButtonCode warningTwoActionsCancel(QWidget* parent, const QString& text, const QString& title, const KGuiItem& primary, const KGuiItem& secondary, const KGuiItem& cancel, const QString& dontAsk, Options) {
    return static_cast<ButtonCode>(ask(parent, QMessageBox::Warning, title, text, primary, PrimaryAction, secondary, SecondaryAction, &cancel, Cancel, dontAsk));
}
ButtonCode warningContinueCancel(QWidget* parent, const QString& text, const QString& title, const KGuiItem& contItem, const KGuiItem& cancel, const QString& dontAsk, Options) {
    return static_cast<ButtonCode>(ask(parent, QMessageBox::Warning, title, text, contItem, Continue, cancel, Cancel, nullptr, Cancel, dontAsk));
}
ButtonCode warningContinueCancelList(QWidget* parent, const QString& text, const QStringList& details, const QString& title, const KGuiItem& contItem, const QString& dontAsk, Options) {
    const KGuiItem cancel = KStandardGuiItem::cancel();
    return static_cast<ButtonCode>(ask(parent, QMessageBox::Warning, title, text, contItem, Continue, cancel, Cancel, nullptr, Cancel, dontAsk, details.join(QLatin1Char('\n'))));
}
void enableMessage(const QString& name) {
    QSettings s(settingsFile(QString()), QSettings::IniFormat);
    s.remove(QStringLiteral("DontAsk/") + name);
}
void enableAllMessages() {
    QSettings s(settingsFile(QString()), QSettings::IniFormat);
    s.remove(QStringLiteral("DontAsk"));
}
bool shouldBeShownContinue(const QString& name) { return savedAnswer(name) == 0; }
}

static KAboutData g_about;

KAboutData::KAboutData(const QString& componentName, const QString& displayName, const QString& version, const QString& shortDescription, int license, const QString& copyright, const QString& otherText, const QString& homePage, const QString& bugAddress)
    : m_component(componentName), m_display(displayName), m_version(version), m_short(shortDescription), m_copyright(copyright), m_other(otherText), m_home(homePage), m_bugs(bugAddress), m_license(license) {}
void KAboutData::setApplicationData(const KAboutData& about)
{
    g_about = about;
    QCoreApplication::setOrganizationName(QStringLiteral("KMyMoney"));
    QCoreApplication::setOrganizationDomain(QString::fromUtf8(about.m_domain.isEmpty() ? QByteArray("kmymoney.org") : about.m_domain));
    QCoreApplication::setApplicationName(about.m_component.isEmpty() ? QStringLiteral("kmymoney") : about.m_component);
    QGuiApplication::setApplicationDisplayName(about.m_display.isEmpty() ? QStringLiteral("KMyMoney") : about.m_display);
    QCoreApplication::setApplicationVersion(about.m_version);
}
KAboutData KAboutData::applicationData() { return g_about; }
KAboutData& KAboutData::addAuthor(const QString&, const QString&, const QString&, const QString&) { return *this; }
KAboutData& KAboutData::addCredit(const QString&, const QString&, const QString&, const QString&) { return *this; }
KAboutData& KAboutData::setOrganizationDomain(const QByteArray& domain) { m_domain = domain; return *this; }
KAboutData& KAboutData::setDesktopFileName(const QString& name) { m_desktop = name; return *this; }

KAboutApplicationDialog::KAboutApplicationDialog(const KAboutData& about, QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(about.displayName());
    auto* layout = new QVBoxLayout(this);
    auto* label = new QLabel(QStringLiteral("<h2>%1</h2><p>%2</p><p>%3</p>").arg(about.displayName(), about.version(), about.shortDescription()), this);
    label->setTextFormat(Qt::RichText);
    layout->addWidget(label);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}

void (*KCrash::s_fn)() = nullptr;

KColorScheme::KColorScheme(QPalette::ColorGroup group, ColorSet set)
    : m_palette(QApplication::palette()), m_set(set)
{
    m_palette.setCurrentColorGroup(group);
}
QBrush KColorScheme::foreground(ForegroundRole role) const
{
    switch (role) {
    case LinkText: return m_palette.link();
    case VisitedText: return m_palette.linkVisited();
    case NegativeText: return QBrush(QColor(180, 30, 30));
    case PositiveText: return QBrush(QColor(20, 130, 40));
    case NeutralText: return QBrush(QColor(160, 120, 20));
    case InactiveText: return m_palette.brush(QPalette::Disabled, QPalette::Text);
    case ActiveText: return m_palette.highlightedText();
    case NormalText:
    default:
        if (m_set == Selection) return m_palette.highlightedText();
        if (m_set == Window) return m_palette.windowText();
        return m_palette.text();
    }
}
QBrush KColorScheme::background(BackgroundRole role) const
{
    switch (role) {
    case AlternateBackground: return m_palette.alternateBase();
    case ActiveBackground:
    case LinkBackground: return m_palette.highlight();
    case NegativeBackground: return QBrush(QColor(255, 220, 220));
    case PositiveBackground: return QBrush(QColor(220, 255, 220));
    case NeutralBackground: return QBrush(QColor(255, 245, 210));
    case NormalBackground:
    default:
        if (m_set == Selection) return m_palette.highlight();
        if (m_set == Window) return m_palette.window();
        return m_palette.base();
    }
}

QList<KActionCollection*> KActionCollection::s_all;

KActionCollection::KActionCollection(QObject* parent, const QString& name) : QObject(parent), m_component(name)
{
    s_all.append(this);
}
QAction* KActionCollection::addAction(const QString& actionName, QAction* action)
{
    if (!action) return nullptr;
    action->setObjectName(actionName);
    if (action->parent() == nullptr) action->setParent(this);
    m_byName.insert(actionName, action);
    if (!m_order.contains(action)) m_order.append(action);
    return action;
}
QAction* KActionCollection::addAction(const QString& actionName)
{
    if (auto* existing = m_byName.value(actionName)) return existing;
    return addAction(actionName, new QAction(this));
}
QAction* KActionCollection::addAction(const QString& actionName, const QObject* receiver, const char* slot)
{
    QAction* action = addAction(actionName);
    if (receiver && slot)
        QObject::connect(action, SIGNAL(triggered(bool)), receiver, slot);
    return action;
}
QAction* KActionCollection::action(const QString& actionName) const { return m_byName.value(actionName, nullptr); }
QAction* KActionCollection::action(int index) const { return (index >= 0 && index < m_order.size()) ? m_order.at(index) : nullptr; }

KToggleAction::KToggleAction(QObject* parent) : QAction(parent) { setCheckable(true); }
KToggleAction::KToggleAction(const QString& text, QObject* parent) : QAction(text, parent) { setCheckable(true); }
KDualAction::KDualAction(QObject* parent) : KToggleAction(parent)
{
    connect(this, &QAction::toggled, this, [this](bool) { updateText(); });
}
KRecentFilesAction::KRecentFilesAction(QObject* parent) : QAction(parent) {}
void KRecentFilesAction::addUrl(const QUrl& url, const QString&)
{
    m_urls.removeAll(url);
    m_urls.prepend(url);
    while (m_urls.size() > m_max) m_urls.removeLast();
    rebuild();
}
void KRecentFilesAction::removeUrl(const QUrl& url) { m_urls.removeAll(url); rebuild(); }
void KRecentFilesAction::rebuild()
{
    auto* menu = this->menu();
    if (!menu) { menu = new QMenu; setMenu(menu); }
    menu->clear();
    for (const QUrl& url : m_urls) {
        QAction* action = menu->addAction(url.fileName().isEmpty() ? url.toString() : url.fileName());
        connect(action, &QAction::triggered, this, [this, url] { Q_EMIT urlSelected(url); });
    }
}
void KRecentFilesAction::loadEntries(const KConfigGroup& group)
{
    m_urls.clear();
    const int count = group.readEntry("Number", 0);
    for (int i = 0; i < count; ++i) {
        const QString value = group.readEntry(QStringLiteral("File%1").arg(i), QString());
        if (!value.isEmpty()) m_urls.append(QUrl::fromUserInput(value));
    }
    rebuild();
}
void KRecentFilesAction::saveEntries(const KConfigGroup& group)
{
    KConfigGroup writable = group;
    writable.writeEntry("Number", m_urls.size());
    for (int i = 0; i < m_urls.size(); ++i)
        writable.writeEntry(QStringLiteral("File%1").arg(i), m_urls.at(i).toString());
}

namespace KStandardAction {
const char* name(StandardAction action)
{
    switch (action) {
    case New: return "file_new";
    case Open: return "file_open";
    case OpenRecent: return "file_open_recent";
    case Save: return "file_save";
    case SaveAs: return "file_save_as";
    case Revert: return "file_revert";
    case Close: return "file_close";
    case Print: return "file_print";
    case PrintPreview: return "file_print_preview";
    case Quit: return "file_quit";
    case Preferences: return "options_configure";
    case ShowMenubar: return "options_show_menubar";
    case ShowStatusbar: return "options_show_statusbar";
    case KeyBindings: return "options_configure_keybinding";
    case ConfigureToolbars: return "options_configure_toolbars";
    case Undo: return "edit_undo";
    case Redo: return "edit_redo";
    case Cut: return "edit_cut";
    case Copy: return "edit_copy";
    case Paste: return "edit_paste";
    case Find: return "edit_find";
    case Replace: return "edit_replace";
    case AboutApp: return "help_about_app";
    case HelpContents: return "help_contents";
    case ActionNone: break;
    }
    return "";
}
}

KXMLGUIClient::~KXMLGUIClient() = default;
KActionCollection* KXMLGUIClient::actionCollection() const
{
    if (!m_collection) {
        QObject* parent = dynamic_cast<QObject*>(const_cast<KXMLGUIClient*>(this));
        m_collection = new KActionCollection(parent, QStringLiteral("client"));
    }
    return m_collection;
}
QString KXMLGUIClient::findXmlFile(const QString& file) const
{
    if (file.isEmpty()) return {};
    if (QFileInfo::exists(file)) return QFileInfo(file).absoluteFilePath();
    const QStringList roots = {
        QCoreApplication::applicationDirPath(),
        QCoreApplication::applicationDirPath() + QStringLiteral("/../share/kxmlgui5/kmymoney"),
        QStringLiteral("/data/sandboxes/kmymoney/src/kmymoney-5.2.2/kmymoney"),
        QStringLiteral("/data/sandboxes/kmymoney/prefix/share/kxmlgui5/kmymoney")
    };
    for (const QString& root : roots) {
        const QString path = root + QLatin1Char('/') + file;
        if (QFileInfo::exists(path)) return path;
        QDirIterator it(root, QDir::Dirs | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
        Q_UNUSED(it);
    }
    const QString located = QStandardPaths::locate(QStandardPaths::GenericDataLocation, QStringLiteral("kxmlgui5/kmymoney/") + file);
    return located;
}
void KXMLGUIClient::setXMLFile(const QString& file, bool merge, bool)
{
    m_merge = merge;
    m_xmlFile = findXmlFile(file);
    if (m_xmlFile.isEmpty()) m_xmlFile = file;
}

KXMLGUIFactory::KXMLGUIFactory(KXMLGUIBuilder* builder, QObject* parent) : QObject(parent), m_builder(builder) {}

static void addMenuActions(QMenu* menu, KActionCollection* collection, QXmlStreamReader& xml)
{
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isEndElement() && xml.name() == QLatin1String("Menu")) return;
        if (!xml.isStartElement()) continue;
        if (xml.name() == QLatin1String("Action")) {
            const QString actionName = xml.attributes().value(QStringLiteral("name")).toString();
            if (collection) {
                if (QAction* action = collection->action(actionName)) menu->addAction(action);
            }
        } else if (xml.name() == QLatin1String("Separator")) {
            menu->addSeparator();
        } else if (xml.name() == QLatin1String("text")) {
            menu->setTitle(xml.readElementText());
        } else if (xml.name() == QLatin1String("Menu")) {
            const QString menuName = xml.attributes().value(QStringLiteral("name")).toString();
            QMenu* sub = menu->addMenu(menuName);
            addMenuActions(sub, collection, xml);
        } else if (xml.name() == QLatin1String("DefineGroup") || xml.name() == QLatin1String("Merge") || xml.name() == QLatin1String("MergeLocal")) {
            xml.skipCurrentElement();
        }
    }
}

void KXMLGUIFactory::rebuild()
{
    auto* window = m_builder ? qobject_cast<KXmlGuiWindow*>(m_builder->widget()) : nullptr;
    if (!window) return;
    QMenuBar* bar = window->menuBar();
    bar->clear();
    auto ensure = [](KActionCollection* collection, const char* id, const QString& text) {
        if (!collection->action(QLatin1String(id))) {
            auto* action = new QAction(text, collection);
            collection->addAction(QLatin1String(id), action);
        }
    };
    for (KXMLGUIClient* client : m_clients) {
        KActionCollection* collection = client->actionCollection();
        if (client == dynamic_cast<KXMLGUIClient*>(window)) {
            ensure(collection, "file_new", QObject::tr("&New"));
            ensure(collection, "file_open", QObject::tr("&Open..."));
            ensure(collection, "file_save", QObject::tr("&Save"));
            ensure(collection, "file_save_as", QObject::tr("Save &As..."));
            ensure(collection, "file_quit", QObject::tr("&Quit"));
            if (!collection->action(QLatin1String("options_show_menubar")))
                collection->addAction(QLatin1String("options_show_menubar"), new KToggleAction(QObject::tr("Show &Menubar"), collection));
            if (!collection->action(QLatin1String("options_show_statusbar")))
                collection->addAction(QLatin1String("options_show_statusbar"), new KToggleAction(QObject::tr("Show St&atusbar"), collection));
        }
        QFile file(client->xmlFile());
        if (!file.open(QIODevice::ReadOnly)) continue;
        QXmlStreamReader xml(&file);
        while (!xml.atEnd()) {
            xml.readNext();
            if (!xml.isStartElement() || xml.name() != QLatin1String("Menu")) continue;
            const QString menuName = xml.attributes().value(QStringLiteral("name")).toString();
            QMenu* menu = nullptr;
            const QString title = menuName.isEmpty() ? QStringLiteral("Menu") : menuName;
            for (QAction* action : bar->actions()) {
                if (action->menu() && action->text() == title) { menu = action->menu(); break; }
            }
            if (!menu) menu = bar->addMenu(title);
            if (menuName == QLatin1String("file")) {
                const char* ids[] = {"file_new", "file_open", "file_open_recent", "file_save", "file_save_as", "file_close", "file_print", "file_quit"};
                for (const char* id : ids) {
                    if (QAction* action = collection->action(QLatin1String(id))) {
                        if (!menu->actions().contains(action)) menu->addAction(action);
                    }
                }
                menu->addSeparator();
            }
            addMenuActions(menu, collection, xml);
        }
    }
}
void KXMLGUIFactory::addClient(KXMLGUIClient* client)
{
    if (!client || m_clients.contains(client)) { rebuild(); return; }
    client->setFactory(this);
    m_clients.append(client);
    rebuild();
}
void KXMLGUIFactory::removeClient(KXMLGUIClient* client)
{
    m_clients.removeAll(client);
    if (client) client->setFactory(nullptr);
    rebuild();
}

QList<KMainWindow*> KMainWindow::s_members;
KMainWindow::KMainWindow(QWidget* parent, Qt::WindowFlags flags) : QMainWindow(parent, flags)
{
    s_members.append(this);
    setWindowTitle(QStringLiteral("KMyMoney"));
}
KMainWindow::~KMainWindow() { s_members.removeAll(this); }
QList<KMainWindow*> KMainWindow::memberList() { return s_members; }
void KMainWindow::setAutoSaveSettings(const QString& group, bool state) { m_autoSaveGroup = group; m_autoSave = state; }
void KMainWindow::applyMainWindowSettings(const KConfigGroup& group)
{
    const int w = group.readEntry("Width", 1024);
    const int h = group.readEntry("Height", 700);
    resize(w, h);
}
void KMainWindow::saveMainWindowSettings(KConfigGroup& group)
{
    group.writeEntry("Width", width());
    group.writeEntry("Height", height());
}
void KMainWindow::closeEvent(QCloseEvent* event)
{
    if (!queryClose()) { event->ignore(); return; }
    if (m_autoSave) {
        auto cfg = KSharedConfig::openConfig();
        KConfigGroup group = cfg->group(m_autoSaveGroup.isEmpty() ? QStringLiteral("MainWindow") : m_autoSaveGroup);
        saveMainWindowSettings(group);
    }
    QMainWindow::closeEvent(event);
}

KXmlGuiWindow::KXmlGuiWindow(QWidget* parent, Qt::WindowFlags flags)
    : KMainWindow(parent, flags), KXMLGUIBuilder(this), KXMLGUIClient()
{
    m_guiFactory = new KXMLGUIFactory(this, this);
}
KXmlGuiWindow::~KXmlGuiWindow() = default;
void KXmlGuiWindow::setupGUI(StandardWindowOptions, const QString& xmlfile)
{
    const QString file = xmlfile.isEmpty() ? QStringLiteral("kmymoneyui.rc") : xmlfile;
    setXMLFile(file);
    createGUI(file);
}
void KXmlGuiWindow::createGUI(const QString&)
{
    if (m_guiFactory) m_guiFactory->addClient(this);
}
void KXmlGuiWindow::rebuildGui() { if (m_guiFactory) m_guiFactory->rebuild(); }

KPluginMetaData::KPluginMetaData(const QString& fileName, const QJsonObject& meta) : m_file(fileName), m_meta(meta) {}
QString KPluginMetaData::pluginId() const
{
    const QString id = pluginObject().value(QStringLiteral("Id")).toString();
    if (!id.isEmpty()) return id;
    return QFileInfo(m_file).completeBaseName();
}
QString KPluginMetaData::name() const { return pluginObject().value(QStringLiteral("Name")).toString(); }
QString KPluginMetaData::description() const { return pluginObject().value(QStringLiteral("Description")).toString(); }
QString KPluginMetaData::iconName() const { return pluginObject().value(QStringLiteral("Icon")).toString(); }
QString KPluginMetaData::value(const QString& key, const QString& def) const
{
    const QJsonValue v = m_meta.value(key);
    return v.isUndefined() ? def : v.toString();
}
bool KPluginMetaData::isEnabled(const KConfigGroup& group) const
{
    const bool fallback = pluginObject().value(QStringLiteral("EnabledByDefault")).toBool(true);
    if (group.isValid() && group.hasKey(pluginId()))
        return group.readEntry(pluginId(), fallback);
    return fallback;
}
QList<KPluginMetaData> KPluginMetaData::findPlugins(const QString& directory)
{
    return findPlugins(directory, std::function<bool(const KPluginMetaData&)>());
}
QList<KPluginMetaData> KPluginMetaData::findPlugins(const QString& directory, const std::function<bool(const KPluginMetaData&)>& filter)
{
    QList<KPluginMetaData> found;
    QStringList roots = QCoreApplication::libraryPaths();
    roots << QCoreApplication::applicationDirPath() + QStringLiteral("/../lib/plugins");
    roots << QStringLiteral("/data/sandboxes/kmymoney/build/lib/plugins");
    for (const QString& root : roots) {
        QDir dir(root + QLatin1Char('/') + directory);
        if (!dir.exists()) continue;
        const auto files = dir.entryInfoList(QStringList() << QStringLiteral("*.so"), QDir::Files);
        for (const QFileInfo& info : files) {
            QPluginLoader loader(info.absoluteFilePath());
            const QJsonObject meta = loader.metaData().value(QStringLiteral("MetaData")).toObject();
            KPluginMetaData data(info.absoluteFilePath(), meta);
            if (!filter || filter(data)) found.append(data);
        }
    }
    return found;
}
KPluginFactory::Result KPluginFactory::loadFactory(const KPluginMetaData& data)
{
    QPluginLoader loader(data.fileName());
    QObject* object = loader.instance();
    auto* factory = qobject_cast<KPluginFactory*>(object);
    if (!factory) return {nullptr, loader.errorString().isEmpty() ? QStringLiteral("not a KPluginFactory") : loader.errorString()};
    factory->setMetaData(data);
    return {factory, QString()};
}

static QString backupName(const QString& filename, const QString& dir, const QString& extension, int index)
{
    const QFileInfo info(filename);
    const QString folder = dir.isEmpty() ? info.absolutePath() : dir;
    const QString leaf = index <= 0 ? info.fileName() + extension : info.fileName() + QLatin1Char('.') + QString::number(index) + extension;
    return folder + QLatin1Char('/') + leaf;
}
bool KBackup::simpleBackupFile(const QString& filename, const QString& backupDir, const QString& backupExtension)
{
    return QFile::copy(filename, backupName(filename, backupDir, backupExtension, 0));
}
bool KBackup::numberedBackupFile(const QString& filename, const QString& backupDir, const QString& backupExtension, uint maxBackups)
{
    if (!QFileInfo::exists(filename)) return false;
    const uint limit = maxBackups == 0 ? 1 : maxBackups;
    for (uint i = limit; i > 1; --i) {
        const QString newer = backupName(filename, backupDir, backupExtension, static_cast<int>(i - 1));
        const QString older = backupName(filename, backupDir, backupExtension, static_cast<int>(i));
        if (QFileInfo::exists(newer)) {
            QFile::remove(older);
            QFile::rename(newer, older);
        }
    }
    QFile::remove(backupName(filename, backupDir, backupExtension, 1));
    return QFile::copy(filename, backupName(filename, backupDir, backupExtension, 1));
}

static QByteArray kf6Gzip(const QByteArray& in, bool decompress)
{
    if (in.isEmpty()) return {};
    z_stream stream;
    std::memset(&stream, 0, sizeof(stream));
    int rc = decompress ? inflateInit2(&stream, 15 + 16) : deflateInit2(&stream, Z_DEFAULT_COMPRESSION, Z_DEFLATED, 15 + 16, 8, Z_DEFAULT_STRATEGY);
    if (rc != Z_OK) return {};
    stream.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(in.constData()));
    stream.avail_in = static_cast<uInt>(in.size());
    QByteArray out;
    char buf[16384];
    do {
        stream.next_out = reinterpret_cast<Bytef*>(buf);
        stream.avail_out = sizeof(buf);
        rc = decompress ? inflate(&stream, Z_NO_FLUSH) : deflate(&stream, stream.avail_in ? Z_NO_FLUSH : Z_FINISH);
        const int produced = static_cast<int>(sizeof(buf) - stream.avail_out);
        if (produced > 0) out.append(buf, produced);
    } while (rc == Z_OK);
    if (decompress) inflateEnd(&stream); else deflateEnd(&stream);
    if (rc != Z_STREAM_END && rc != Z_OK) return {};
    return out;
}

KCompressionDevice::KCompressionDevice(const QString& fileName, CompressionType type)
    : m_device(new QFile(fileName)), m_ownsDevice(true), m_autoDelete(true), m_type(type) {}
KCompressionDevice::KCompressionDevice(QIODevice* device, bool autoDelete, CompressionType type)
    : m_device(device), m_ownsDevice(false), m_autoDelete(autoDelete), m_type(type) {}
KCompressionDevice::~KCompressionDevice()
{
    if (isOpen()) close();
    if (m_autoDelete) delete m_device;
}
bool KCompressionDevice::open(OpenMode mode)
{
    if (!m_device) return false;
    if (!m_device->isOpen() && !m_device->open(mode)) {
        setErrorString(m_device->errorString());
        return false;
    }
    m_buf.clear();
    m_pos = 0;
    if (mode & ReadOnly) {
        const QByteArray raw = m_device->readAll();
        m_buf = (m_type == GZip) ? kf6Gzip(raw, true) : raw;
        if (m_type == GZip && m_buf.isEmpty() && !raw.isEmpty()) {
            setErrorString(QStringLiteral("gzip"));
            return false;
        }
    }
    return QIODevice::open(mode);
}
void KCompressionDevice::close()
{
    if ((openMode() & WriteOnly) && m_device) {
        const QByteArray raw = (m_type == GZip) ? kf6Gzip(m_buf, false) : m_buf;
        m_device->write(raw);
    }
    QIODevice::close();
    if (m_device && m_device->isOpen()) m_device->close();
}
bool KCompressionDevice::seek(qint64 position)
{
    if (position < 0 || position > m_buf.size()) return false;
    m_pos = position;
    return QIODevice::seek(position);
}
qint64 KCompressionDevice::readData(char* data, qint64 maxSize)
{
    const qint64 n = qMin(maxSize, static_cast<qint64>(m_buf.size()) - m_pos);
    if (n <= 0) return 0;
    memcpy(data, m_buf.constData() + m_pos, static_cast<size_t>(n));
    m_pos += n;
    return n;
}
qint64 KCompressionDevice::writeData(const char* data, qint64 maxSize)
{
    m_buf.append(data, static_cast<int>(maxSize));
    m_pos = m_buf.size();
    return maxSize;
}

bool KJob::exec()
{
    bool done = false;
    QEventLoop loop;
    const QMetaObject::Connection connection = connect(this, &KJob::result, &loop, [&](KJob*) { done = true; loop.quit(); });
    start();
    if (!done) loop.exec();
    disconnect(connection);
    return error() == 0;
}

namespace KIO {
static void finishLocalStat(StatJob* job)
{
    const QString path = job->url().isLocalFile() ? job->url().toLocalFile() : job->url().toString();
    QFileInfo info(path);
    if (!info.exists()) {
        job->setError(1);
        job->setErrorText(QStringLiteral("not found"));
    } else {
        UDSEntry entry;
        entry.setDir(info.isDir());
        entry.setPath(info.absoluteFilePath());
        job->setEntry(entry);
    }
    job->emitResult();
}
void StatJob::start() { finishLocalStat(this); }
void StoredTransferJob::start()
{
    const QUrl u = url();
    if (m_put) {
        QFile file(u.toLocalFile());
        if (!file.open(QIODevice::WriteOnly)) {
            setError(1);
            setErrorText(file.errorString());
        } else {
            file.write(m_data);
        }
        emitResult();
        return;
    }
    if (u.isLocalFile() || u.scheme().isEmpty()) {
        QFile file(u.isLocalFile() ? u.toLocalFile() : u.toString());
        if (!file.open(QIODevice::ReadOnly)) {
            setError(1);
            setErrorText(file.errorString());
        } else {
            m_data = file.readAll();
        }
        emitResult();
        return;
    }
    QNetworkAccessManager manager;
    QNetworkReply* reply = manager.get(QNetworkRequest(u));
    QEventLoop loop;
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();
    if (reply->error() != QNetworkReply::NoError) {
        setError(1);
        setErrorText(reply->errorString());
    } else {
        m_data = reply->readAll();
    }
    reply->deleteLater();
    emitResult();
}
CommandLauncherJob::CommandLauncherJob(const QString& command, QObject* parent) : Job(parent), m_command(command) {}
void CommandLauncherJob::start()
{
    auto* process = new QProcess(this);
    if (!m_dir.isEmpty()) process->setWorkingDirectory(m_dir);
    process->start(QStringLiteral("/bin/sh"), {QStringLiteral("-c"), m_command});
    connect(process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus) {
        if (code != 0) { setError(code); setErrorText(QStringLiteral("command failed")); }
        emitResult();
    });
}
StatJob* stat(const QUrl& url, StatJob::StatSide, int)
{
    auto* job = new StatJob;
    job->setUrl(url);
    if (QCoreApplication::instance()) job->setParent(QCoreApplication::instance());
    return job;
}
StatJob* statDetails(const QUrl& url, StatJob::StatSide side, int details) { return stat(url, side, details); }
StoredTransferJob* storedGet(const QUrl& url, JobFlags)
{
    auto* job = new StoredTransferJob;
    job->setUrl(url);
    if (QCoreApplication::instance()) job->setParent(QCoreApplication::instance());
    return job;
}
StoredTransferJob* storedPut(const QByteArray& data, const QUrl& url, JobFlags)
{
    auto* job = new StoredTransferJob;
    job->setUrl(url);
    job->setData(data);
    job->setPut(true);
    if (QCoreApplication::instance()) job->setParent(QCoreApplication::instance());
    return job;
}
FileCopyJob* file_copy(const QUrl& src, const QUrl& dest, JobFlags)
{
    QFile::copy(src.toLocalFile(), dest.toLocalFile());
    auto* job = new FileCopyJob;
    if (QCoreApplication::instance()) job->setParent(QCoreApplication::instance());
    return job;
}
CopyJob* copy(const QUrl& src, const QUrl& dest, JobFlags flags)
{
    file_copy(src, dest, flags);
    auto* job = new CopyJob;
    if (QCoreApplication::instance()) job->setParent(QCoreApplication::instance());
    return job;
}
TransferJob* http_post(const QUrl& url, const QByteArray& data, JobFlags)
{
    auto* job = new TransferJob;
    job->setUrl(url);
    job->setData(data);
    if (QCoreApplication::instance()) job->setParent(QCoreApplication::instance());
    return job;
}
}

void KWindowConfig::restoreWindowSize(QWindow* window, const KConfigGroup& group)
{
    if (!window) return;
    const int w = group.readEntry("Width", 0);
    const int h = group.readEntry("Height", 0);
    if (w > 0 && h > 0) window->resize(w, h);
}
void KWindowConfig::saveWindowSize(QWindow* window, KConfigGroup& group)
{
    if (!window) return;
    group.writeEntry("Width", window->width());
    group.writeEntry("Height", window->height());
}

KLed::KLed(QWidget* parent) : QWidget(parent) { setFixedSize(16, 16); }
KLed::KLed(const QColor& color, QWidget* parent) : QWidget(parent), m_color(color) { setFixedSize(16, 16); }
void KLed::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setBrush(m_state == On ? m_color : m_color.darker(300));
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(rect().adjusted(1, 1, -1, -1));
}

KUrlRequester::KUrlRequester(QWidget* parent) : QWidget(parent), m_edit(new KLineEdit(this))
{
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_edit);
    auto* button = new QPushButton(QStringLiteral("..."), this);
    layout->addWidget(button);
    connect(m_edit, &QLineEdit::textChanged, this, &KUrlRequester::textChanged);
    connect(m_edit, &QLineEdit::returnPressed, this, [this] { Q_EMIT returnPressed(m_edit->text()); });
    connect(button, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getOpenFileName(this, QString(), m_edit->text(), m_filter);
        if (!path.isEmpty()) { m_edit->setText(path); Q_EMIT urlSelected(QUrl::fromLocalFile(path)); }
    });
}
KUrlRequester::KUrlRequester(const QUrl& url, QWidget* parent) : KUrlRequester(parent) { setUrl(url); }

KPasswordDialog::KPasswordDialog(QWidget* parent, Options) : QDialog(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(tr("Password"), this));
    m_pass = new QLineEdit(this);
    m_pass->setEchoMode(QLineEdit::Password);
    layout->addWidget(m_pass);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}
void KPasswordDialog::setPrompt(const QString& prompt)
{
    if (auto* label = findChild<QLabel*>()) label->setText(prompt);
}
QString KPasswordDialog::password() const { return m_pass ? m_pass->text() : QString(); }

KMessageWidget::KMessageWidget(QWidget* parent) : QFrame(parent)
{
    setFrameShape(QFrame::StyledPanel);
    auto* layout = new QHBoxLayout(this);
    m_label = new QLabel(this);
    m_label->setTextFormat(Qt::RichText);
    m_label->setOpenExternalLinks(false);
    layout->addWidget(m_label);
    connect(m_label, &QLabel::linkActivated, this, &KMessageWidget::linkActivated);
}
KMessageWidget::KMessageWidget(const QString& text, QWidget* parent) : KMessageWidget(parent) { setText(text); }
void KMessageWidget::setText(const QString& text) { m_label->setText(text); }
QString KMessageWidget::text() const { return m_label->text(); }

KTitleWidget::KTitleWidget(QWidget* parent) : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    m_title = new QLabel(this);
    m_comment = new QLabel(this);
    QFont font = m_title->font();
    font.setBold(true);
    m_title->setFont(font);
    layout->addWidget(m_title);
    layout->addWidget(m_comment);
}
void KTitleWidget::setText(const QString& text) { m_title->setText(text); }
void KTitleWidget::setComment(const QString& comment) { m_comment->setText(comment); }
void KTitleWidget::setIcon(const QIcon&) {}

KPageWidgetItem::KPageWidgetItem(QWidget* widget, const QString& name) : QObject(widget), m_widget(widget), m_name(name) {}
KPageWidgetItem::~KPageWidgetItem() = default;
void KPageWidgetItem::setName(const QString& name) { m_name = name; Q_EMIT changed(); }
void KPageWidgetItem::setEnabled(bool enabled)
{
    m_enabled = enabled;
    if (m_widget) m_widget->setEnabled(enabled);
    Q_EMIT changed();
}

QVariant KPageWidgetModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= m_items.size()) return {};
    if (role == Qt::DisplayRole) return m_items.at(index.row())->name();
    return {};
}
KPageWidgetItem* KPageWidgetModel::addPage(KPageWidgetItem* item)
{
    beginInsertRows({}, m_items.size(), m_items.size());
    m_items.append(item);
    endInsertRows();
    return item;
}

KPageWidget::KPageWidget(QWidget* parent) : QWidget(parent), m_model(new KPageWidgetModel(this))
{
    auto* layout = new QHBoxLayout(this);
    m_list = new QListWidget(this);
    m_list->setMaximumWidth(180);
    m_stack = new QStackedWidget(this);
    layout->addWidget(m_list);
    layout->addWidget(m_stack, 1);
    connect(m_list, &QListWidget::currentRowChanged, this, [this](int row) {
        KPageWidgetItem* previous = currentPage();
        if (row >= 0 && row < m_stack->count()) m_stack->setCurrentIndex(row);
        Q_EMIT currentPageChanged(currentPage(), previous);
    });
}
KPageWidgetItem* KPageWidget::addPage(QWidget* widget, const QString& name)
{
    auto* item = new KPageWidgetItem(widget, name);
    addPage(item);
    return item;
}
void KPageWidget::addPage(KPageWidgetItem* item)
{
    if (!item || !item->widget()) return;
    m_model->addPage(item);
    m_stack->addWidget(item->widget());
    m_list->addItem(item->name());
    if (m_list->currentRow() < 0) m_list->setCurrentRow(0);
}
KPageWidgetItem* KPageWidget::currentPage() const
{
    const int row = m_stack->currentIndex();
    const auto items = m_model->items();
    return (row >= 0 && row < items.size()) ? items.at(row) : nullptr;
}
void KPageWidget::setCurrentPage(KPageWidgetItem* item)
{
    const int row = m_model->items().indexOf(item);
    if (row >= 0) m_list->setCurrentRow(row);
}

KDescendantsProxyModel::KDescendantsProxyModel(QObject* parent) : QAbstractProxyModel(parent) {}
void KDescendantsProxyModel::setSourceModel(QAbstractItemModel* source)
{
    if (sourceModel()) disconnect(sourceModel(), nullptr, this, nullptr);
    QAbstractProxyModel::setSourceModel(source);
    if (source) {
        connect(source, &QAbstractItemModel::modelReset, this, [this] { rebuild(); });
        connect(source, &QAbstractItemModel::rowsInserted, this, [this] { rebuild(); });
        connect(source, &QAbstractItemModel::rowsRemoved, this, [this] { rebuild(); });
        connect(source, &QAbstractItemModel::dataChanged, this, [this] { Q_EMIT dataChanged(index(0, 0), index(rowCount() - 1, columnCount() - 1)); });
    }
    rebuild();
}
void KDescendantsProxyModel::rebuild()
{
    beginResetModel();
    m_rows.clear();
    if (sourceModel()) {
        std::function<void(const QModelIndex&)> walk = [&](const QModelIndex& parent) {
            const int rows = sourceModel()->rowCount(parent);
            for (int row = 0; row < rows; ++row) {
                const QModelIndex child = sourceModel()->index(row, 0, parent);
                m_rows.append(QPersistentModelIndex(child));
                if (sourceModel()->hasChildren(child)) walk(child);
            }
        };
        walk({});
    }
    endResetModel();
}
int KDescendantsProxyModel::rowCount(const QModelIndex& parent) const { return parent.isValid() ? 0 : m_rows.size(); }
int KDescendantsProxyModel::columnCount(const QModelIndex& parent) const
{
    if (parent.isValid() || !sourceModel()) return 0;
    return sourceModel()->columnCount();
}
QModelIndex KDescendantsProxyModel::index(int row, int column, const QModelIndex& parent) const
{
    if (parent.isValid() || row < 0 || row >= m_rows.size() || column < 0) return {};
    return createIndex(row, column);
}
QModelIndex KDescendantsProxyModel::mapToSource(const QModelIndex& proxy) const
{
    if (!proxy.isValid() || proxy.row() >= m_rows.size() || !sourceModel()) return {};
    const QModelIndex rowIndex = m_rows.at(proxy.row());
    return sourceModel()->index(rowIndex.row(), proxy.column(), rowIndex.parent());
}
QModelIndex KDescendantsProxyModel::mapFromSource(const QModelIndex& source) const
{
    if (!source.isValid()) return {};
    const QModelIndex key = source.sibling(source.row(), 0);
    for (int row = 0; row < m_rows.size(); ++row) {
        if (m_rows.at(row) == key) return index(row, source.column());
    }
    return {};
}
QVariant KDescendantsProxyModel::data(const QModelIndex& proxy, int role) const
{
    const QModelIndex source = mapToSource(proxy);
    if (!source.isValid() || !sourceModel()) return {};
    return sourceModel()->data(source, role);
}

KExtraColumnsProxyModel::KExtraColumnsProxyModel(QObject* parent) : QIdentityProxyModel(parent) {}
void KExtraColumnsProxyModel::appendColumn(const QString& header) { m_headers.append(header); }
int KExtraColumnsProxyModel::sourceColumns(const QModelIndex& parent) const
{
    return sourceModel() ? sourceModel()->columnCount(mapToSource(parent)) : 0;
}
int KExtraColumnsProxyModel::columnCount(const QModelIndex& parent) const
{
    return sourceColumns(parent) + m_headers.size();
}
QVariant KExtraColumnsProxyModel::extraColumnData(const QModelIndex&, int, int, int) const { return {}; }
QVariant KExtraColumnsProxyModel::data(const QModelIndex& proxy, int role) const
{
    const int base = sourceModel() ? sourceModel()->columnCount() : 0;
    if (proxy.column() >= base)
        return extraColumnData(proxy.parent(), proxy.row(), proxy.column() - base, role);
    return QIdentityProxyModel::data(proxy, role);
}
QVariant KExtraColumnsProxyModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    const int base = sourceModel() ? sourceModel()->columnCount() : 0;
    if (orientation == Qt::Horizontal && section >= base && role == Qt::DisplayRole)
        return m_headers.value(section - base);
    return QIdentityProxyModel::headerData(section, orientation, role);
}
QModelIndex KExtraColumnsProxyModel::index(int row, int column, const QModelIndex& parent) const
{
    const int base = sourceColumns(parent);
    if (column >= base) return createIndex(row, column);
    return QIdentityProxyModel::index(row, column, parent);
}
QModelIndex KExtraColumnsProxyModel::mapToSource(const QModelIndex& proxy) const
{
    const int base = sourceModel() ? sourceModel()->columnCount() : 0;
    if (!proxy.isValid() || proxy.column() >= base) return {};
    return QIdentityProxyModel::mapToSource(proxy);
}

namespace Sonnet {
Highlighter::Highlighter(QTextEdit* parent) : QSyntaxHighlighter(static_cast<QObject*>(parent))
{
    if (parent) setDocument(parent->document());
}
}

KCModule::KCModule(QObject* parent) : QWidget(qobject_cast<QWidget*>(parent)) {}
KCModule::KCModule(QWidget* parent) : QWidget(parent) {}

QHash<QString, KConfigDialog*> KConfigDialog::s_dialogs;
KConfigDialog::KConfigDialog(QWidget* parent, const QString& name, KCoreConfigSkeleton*)
    : QDialog(parent), m_name(name), m_pages(new KPageWidget(this))
{
    setObjectName(name);
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(m_pages);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel | QDialogButtonBox::Apply | QDialogButtonBox::RestoreDefaults | QDialogButtonBox::Help, this);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::clicked, this, [this, buttons](QAbstractButton* button) {
        if (buttons->buttonRole(button) == QDialogButtonBox::ApplyRole) Q_EMIT settingsChanged(m_name);
    });
    s_dialogs.insert(name, this);
}
KConfigDialog* KConfigDialog::exists(const QString& name) { return s_dialogs.value(name, nullptr); }
KPageWidgetItem* KConfigDialog::addPage(QWidget* page, const QString& itemName, const QString&, const QString&)
{
    return m_pages->addPage(page, itemName);
}
KConfigDialogManager::KConfigDialogManager(QWidget* parent, KCoreConfigSkeleton*) : QObject(parent) {}

AlkOnlineQuotesProfileManager& AlkOnlineQuotesProfileManager::instance()
{
    static AlkOnlineQuotesProfileManager manager;
    return manager;
}
AlkOnlineQuotesProfileManager::AlkOnlineQuotesProfileManager() = default;
AlkOnlineQuotesProfile* AlkOnlineQuotesProfileManager::profile(const QString& name) const { return m_profiles.value(name, nullptr); }
void AlkOnlineQuotesProfileManager::addProfile(AlkOnlineQuotesProfile* profile)
{
    if (profile) m_profiles.insert(profile->name(), profile);
}
QStringList AlkOnlineQuotesProfileManager::profileNames() const { return m_profiles.keys(); }
AlkOnlineQuotesProfile::AlkOnlineQuotesProfile(const QString& name, Type type, const QString&, QObject* parent)
    : QObject(parent), m_name(name), m_type(type) {}
AlkOnlineQuoteSource::AlkOnlineQuoteSource(const QString& name, AlkOnlineQuotesProfile*) : m_name(name) {}
void AlkOnlineQuote::launch(const QString&, const QString& id, const QString& symbol)
{
    const QString message = QStringLiteral("Online quotes are not available in this build");
    Q_EMIT status(message);
    Q_EMIT error(message);
    Q_EMIT failed(id, symbol);
}
AlkOnlineQuotesWidget::AlkOnlineQuotesWidget(QWidget* parent) : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    auto* list = new QLabel(tr("Online quote sources are not available in this build."), this);
    list->setWordWrap(true);
    m_list = list;

    // Preferences Apply calls animateClick() on the first QPushButton
    // inside quoteDetailsWidget(). A missing button is a null call.
    auto* details = new QWidget(this);
    auto* detailsLayout = new QVBoxLayout(details);
    auto* note = new QLabel(tr("Price updates from the network can be added later."), details);
    note->setWordWrap(true);
    auto* accept = new QPushButton(tr("Accept"), details);
    detailsLayout->addWidget(note);
    detailsLayout->addWidget(accept, 0, Qt::AlignLeft);
    m_details = details;

    layout->addWidget(m_list);
    layout->addWidget(m_details);
}

namespace QKeychain {
Job::Job(const QString& service, QObject* parent) : QObject(parent), m_service(service) {}
Job::~Job() = default;
void Job::finish(Error err, const QString& text)
{
    m_error = err;
    m_errorString = text;
    Q_EMIT finished(this);
    if (m_autoDelete) deleteLater();
}
void Job::start()
{
    QSettings settings(settingsFile(QStringLiteral("kmymoney/keychain.ini")), QSettings::IniFormat);
    const QString path = m_service + QLatin1Char('/') + m_key;
    if (auto* writer = dynamic_cast<WritePasswordJob*>(this)) {
        settings.setValue(path, writer->textData());
        finish(NoError, QString());
        return;
    }
    if (dynamic_cast<DeletePasswordJob*>(this)) {
        settings.remove(path);
        finish(NoError, QString());
        return;
    }
    if (auto* reader = dynamic_cast<ReadPasswordJob*>(this)) {
        if (!settings.contains(path)) {
            finish(EntryNotFound, QStringLiteral("not found"));
            return;
        }
        reader->m_text = settings.value(path).toString();
        finish(NoError, QString());
    }
}
}
