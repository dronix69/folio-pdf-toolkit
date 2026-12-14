#pragma once

#include "commands.h"

#include <QString>
#include <QStringList>

#include <atomic>
#include <functional>

// The built-in way to make a PDF from pictures, used when img2pdf is not
// installed. It draws every picture on its page and lets Qt write the PDF:
// the pages, margins and orientation are the same, but JPEG data is encoded
// again, which is why the window says so.
bool writePictures(const QStringList &pictures, const QString &output, const ImagePageOptions &options,
                   const std::function<void(int)> &progress, const std::atomic<bool> &stop, QString *error);
