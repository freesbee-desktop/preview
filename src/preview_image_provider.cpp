#include "preview_image_provider.h"
#include "preview_controller.h"

PreviewImageProvider::PreviewImageProvider(PreviewController *controller)
    : QQuickImageProvider(QQuickImageProvider::Image)
    , m_controller(controller)
{
}

QImage PreviewImageProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    if (!m_controller)
        return {};

    // Expected id: "main/<rev>/<index>" or "thumb/<rev>/<index>"
    const QStringList parts = id.split(QLatin1Char('/'));
    if (parts.size() < 3)
        return {};

    bool ok = false;
    const int index = parts[2].toInt(&ok);
    if (!ok || index < 0)
        return {};

    QImage img;
    if (parts[0] == QStringLiteral("main"))
        img = m_controller->renderMainImage(index, requestedSize);
    else if (parts[0] == QStringLiteral("thumb"))
        img = m_controller->renderThumbnail(index, requestedSize);

    if (size)
        *size = img.size();
    return img;
}
