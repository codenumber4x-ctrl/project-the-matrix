#include "apps/desktop/pages/outline.hpp"

#include <QHeaderView>
#include <QScrollBar>
#include <QVBoxLayout>
#include <algorithm>
#include <array>
#include <set>

#include "apps/desktop/icons.hpp"
#include "apps/desktop/layout.hpp"
#include "apps/desktop/text.hpp"
#include "apps/desktop/view/load_shapes.hpp"

namespace matrix::desktop {

namespace {

constexpr int kId = Qt::UserRole;
constexpr int kKey = Qt::UserRole + 1;  // of a group, to keep it open or closed

/// The worst state wins for a group.
int weight(const std::string& state) {
    constexpr std::array<const char*, 6> kOrder{"ok",      "out_of_date", "warning",
                                                "missing", "running",     "failed"};
    const auto found = std::find(kOrder.begin(), kOrder.end(), state);
    return found == kOrder.end() ? 0 : static_cast<int>(found - kOrder.begin());
}

QString group_name(const std::string& kind) {
    static const std::map<std::string, const char*> names = {
        {"part", QT_TRANSLATE_NOOP("Outline", "Parts")},
        {"mesh", QT_TRANSLATE_NOOP("Outline", "Meshes")},
        {"material", QT_TRANSLATE_NOOP("Outline", "Materials")},
        {"study", QT_TRANSLATE_NOOP("Outline", "Studies")},
        {"run", QT_TRANSLATE_NOOP("Outline", "Results")},
        {"camera", QT_TRANSLATE_NOOP("Outline", "Cameras")},
        {"picture", QT_TRANSLATE_NOOP("Outline", "Pictures")},
        {"room", QT_TRANSLATE_NOOP("Outline", "Rooms")},
        {"sound", QT_TRANSLATE_NOOP("Outline", "Sounds")},
        {"view", QT_TRANSLATE_NOOP("Outline", "Saved views")},
    };
    const auto found = names.find(kind);
    return found == names.end() ? plain(kind) + "s" : Outline::tr(found->second);
}

void set_state(QTreeWidgetItem* row, const std::string& state) {
    row->setIcon(1, state_icon(state));
    row->setText(1, look_of(state).word);
}

}  // namespace

bool fits(const Item& item, const QString& words) {
    for (const QString& word : words.split(' ', Qt::SkipEmptyParts)) {
        const auto value = word.section(':', 1).toLower();
        const auto has = [&](const QString& text) { return text.toLower().contains(value); };
        bool good = false;
        if (word.startsWith("kind:", Qt::CaseInsensitive)) {
            good = has(qs(item.kind)) || has(qs(tissue_of(item)));
        } else if (word.startsWith("state:", Qt::CaseInsensitive)) {
            good = has(qs(item.state)) || has(look_of(item.state).word) ||
                   (item.suppressed && has("suppressed"));
        } else if (word.startsWith("tag:", Qt::CaseInsensitive)) {
            good = std::any_of(item.tags.begin(), item.tags.end(),
                               [&](const auto& tag) { return has(qs(tag)); });
        } else {
            good = qs(item.name).contains(word, Qt::CaseInsensitive) ||
                   qs(item.id).compare(word, Qt::CaseInsensitive) == 0;
        }
        if (!good) return false;
    }
    return true;
}

Outline::Outline(SessionLink& link, Selection& selection, QWidget* parent)
    : QWidget(parent), link_(link), selection_(selection), search_(new QLineEdit), tree_(new QTreeWidget) {
    auto* column = new QVBoxLayout(this);
    column->setContentsMargins(scaled(6), scaled(6), scaled(4), scaled(6));
    column->setSpacing(scaled(6));
    search_->setObjectName("outline_filter");
    search_->setPlaceholderText(tr("Filter: name, or kind: state: tag:"));
    search_->setAccessibleName(tr("Filter the outline"));
    search_->setToolTip(tr("Type a part of a name, or for example kind:muscle, state:failed, or tag:left."));
    search_->setClearButtonEnabled(true);
    column->addWidget(search_);
    tree_->setObjectName("outline");
    tree_->setAccessibleName(tr("Outline"));
    tree_->setHeaderLabels({tr("Item"), tr("State")});
    tree_->setSelectionMode(QAbstractItemView::ExtendedSelection);
    tree_->setContextMenuPolicy(Qt::CustomContextMenu);
    tree_->setUniformRowHeights(true);
    tree_->setIndentation(scaled(13));
    tree_->setIconSize({scaled(14), scaled(14)});
    tree_->header()->setStretchLastSection(false);
    tree_->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    tree_->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    tree_->header()->setMinimumSectionSize(scaled(60));
    column->addWidget(tree_, 1);

    connect(search_, &QLineEdit::textChanged, this, &Outline::filter_outline);
    connect(search_, &QLineEdit::returnPressed, this,
            [this] { selection_.set(filter_outline(search_->text())); });
    connect(tree_, &QTreeWidget::itemSelectionChanged, this, &Outline::selection_from_tree);
    connect(tree_, &QTreeWidget::itemActivated, this, [this](QTreeWidgetItem* row) {
        const QString id = row->data(0, kId).toString();
        if (!id.isEmpty()) emit opened(id);
    });
    connect(tree_, &QTreeWidget::customContextMenuRequested, this,
            [this](const QPoint& point) { emit menu_wanted(tree_->viewport()->mapToGlobal(point)); });
    connect(&selection_, &Selection::changed, this, &Outline::selection_to_tree);
    connect(&link_, &SessionLink::changed, this, &Outline::refresh_outline);
}

QSize Outline::sizeHint() const { return {scaled(300), scaled(400)}; }

void Outline::refresh_outline() {
    std::set<QString> closed;
    for (const auto& [key, row] : groups_) {
        if (!row->isExpanded()) closed.insert(qs(key));
    }
    const int place = tree_->verticalScrollBar()->value();
    own_change_ = true;
    tree_->clear();
    rows_.clear();
    groups_.clear();
    items_.clear();
    const auto items = link_.session().items();
    for (const auto& item : items) items_[item.id] = item;
    for (const auto& item : items) add(item);
    if (items.empty()) {
        auto* row =
            new QTreeWidgetItem(tree_, {link_.session().is_open() ? tr("No parts yet") : tr("No project")});
        row->setFlags(Qt::ItemIsEnabled);
    }
    for (const auto& [key, row] : groups_) {
        row->setExpanded(!closed.contains(qs(key)));
        const std::string kind = key.substr(0, key.find('/'));
        row->setText(0, row->data(0, kKey).toString() + QString(" (%1)").arg(row->childCount()));
        if (key == kind && groups_.contains(kind) && row->childCount() > 0 &&
            row->child(0)->data(0, kId).isNull()) {
            row->setText(0, row->data(0, kKey).toString());
        }
    }
    own_change_ = false;
    filter_outline(search_->text());
    update_hidden();
    selection_to_tree();
    tree_->verticalScrollBar()->setValue(place);
}

void Outline::add(const Item& item) {
    if (rows_.contains(item.id)) return;
    const auto group = [&](const std::string& key, const QString& name, QTreeWidgetItem* above) {
        auto& row = groups_[key];
        if (!row) {
            row = above ? new QTreeWidgetItem(above) : new QTreeWidgetItem(tree_);
            row->setData(0, kKey, name);
            row->setExpanded(true);
            set_state(row, "ok");
            row->setData(1, kKey, 0);
        }
        return row;
    };
    QTreeWidgetItem* above = nullptr;
    const auto parent = items_.find(item.parent);
    if (parent != items_.end() && parent->second.kind == item.kind) {
        add(parent->second);
        above = rows_[item.parent];
    } else {
        above = group(item.kind, group_name(item.kind), nullptr);
        const std::string tissue = item.kind == "part" ? tissue_of(item) : "";
        if (!tissue.empty()) above = group("part/" + tissue, plain(tissue) + "s", above);
    }
    auto* row = new QTreeWidgetItem(above, {qs(item.name)});
    row->setData(0, kId, qs(item.id));
    set_state(row, item.state);
    if (item.suppressed) {
        row->setText(1, tr("Suppressed"));
        row->setIcon(1, state_icon("missing"));
        QFont font = row->font(0);
        font.setStrikeOut(true);
        row->setFont(0, font);
    }
    if (item.kind == "part") row->setIcon(0, colour_icon(colour_of(item)));
    QString tip = qs(item.name) + "\n" + look_of(item.state).word;
    if (!item.note.empty()) tip += ": " + qs(item.note);
    row->setToolTip(0, tip);
    row->setToolTip(1, tip);
    rows_[item.id] = row;
    for (auto* up = above; up && !item.suppressed; up = up->parent()) {
        if (up->data(0, kId).isValid() || up->data(1, kKey).toInt() >= weight(item.state)) continue;
        up->setData(1, kKey, weight(item.state));
        set_state(up, item.state);
    }
}

QStringList Outline::filter_outline(const QString& words) {
    QStringList found;
    for (const auto& [id, row] : rows_) row->setHidden(true);
    for (const auto& [key, row] : groups_) row->setHidden(!words.trimmed().isEmpty());
    for (const auto& [id, row] : rows_) {
        if (!fits(items_.at(id), words)) continue;
        found << qs(id);
        for (auto* up = row; up; up = up->parent()) up->setHidden(false);
    }
    return found;
}

QStringList Outline::shown_ids() const {
    QStringList found;
    for (const auto& [id, row] : rows_) {
        if (!row->isHidden()) found << qs(id);
    }
    return found;
}

void Outline::update_hidden() {
    if (!is_hidden_) return;
    for (const auto& [id, row] : rows_) {
        const bool hidden = is_hidden_(qs(id));
        row->setForeground(0, hidden ? colours().hint : colours().text);
        QFont font = row->font(0);
        font.setItalic(hidden);
        row->setFont(0, font);
    }
}

void Outline::selection_from_tree() {
    if (own_change_) return;
    QStringList ids;
    const std::function<void(const QTreeWidgetItem*)> take = [&](const QTreeWidgetItem* row) {
        const QString id = row->data(0, kId).toString();
        if (!id.isEmpty() && !ids.contains(id)) ids << id;
        // A group stands for all that is in it.
        for (int i = 0; id.isEmpty() && i < row->childCount(); ++i) {
            if (!row->child(i)->isHidden()) take(row->child(i));
        }
    };
    for (const auto* row : tree_->selectedItems()) take(row);
    own_change_ = true;
    selection_.set(ids);
    own_change_ = false;
}

void Outline::selection_to_tree() {
    if (own_change_) return;
    own_change_ = true;
    tree_->clearSelection();
    bool first = true;
    for (const auto& id : selection_.ids()) {
        const auto found = rows_.find(id.toStdString());
        if (found == rows_.end()) continue;
        if (first)
            tree_->setCurrentItem(found->second, 0, QItemSelectionModel::Select | QItemSelectionModel::Rows);
        found->second->setSelected(true);
        if (first) tree_->scrollToItem(found->second);
        first = false;
    }
    own_change_ = false;
}

}  // namespace matrix::desktop
