#pragma once

#include <QWidget>
#include <QSplitter>
#include "OcctViewWidget.h"

namespace m2c::gui {

class DualViewWidget : public QWidget {
    Q_OBJECT
public:
    explicit DualViewWidget(QWidget* parent = nullptr);

    OcctViewWidget* meshView() const { return m_meshView; }
    OcctViewWidget* cadView() const { return m_cadView; }

    void fitAllViews();
    void syncViews();

private:
    QSplitter* m_splitter;
    OcctViewWidget* m_meshView;
    OcctViewWidget* m_cadView;
};

} // namespace m2c::gui
