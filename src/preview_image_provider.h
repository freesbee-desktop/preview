#pragma once

#include <QQuickImageProvider>

class PreviewController;

class PreviewImageProvider final : public QQuickImageProvider {
public:
    explicit PreviewImageProvider(PreviewController *controller);

    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;

private:
    PreviewController *m_controller = nullptr;
};
