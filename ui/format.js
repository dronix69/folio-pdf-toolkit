.pragma library

function name(path) {
    const parts = String(path).split("/");
    return parts[parts.length - 1];
}

function size(bytes) {
    if (!bytes || bytes < 0)
        return "";
    if (bytes < 1024)
        return bytes + " B";
    const units = ["KB", "MB", "GB"];
    let value = bytes / 1024;
    let unit = 0;
    while (value >= 1024 && unit < units.length - 1) {
        value /= 1024;
        ++unit;
    }
    return value.toFixed(value >= 10 ? 0 : 1) + " " + units[unit];
}

function pathFromUrl(url) {
    let path = String(url);
    if (path.indexOf("file://") === 0)
        path = path.substring(7);
    return decodeURIComponent(path);
}

// A local path as a URL QML can load: every part is escaped, so a name with
// a space or a # is still the file it is.
function fileUrl(path) {
    const parts = String(path).split("/");
    for (let i = 0; i < parts.length; ++i)
        parts[i] = encodeURIComponent(parts[i]);
    return "file://" + parts.join("/");
}

// A page drawn by Qt PDF, through the pdfpage image provider.
function pdfPageUrl(path, page, width) {
    return "image://pdfpage/" + encodeURIComponent(path) + "?page=" + page + "&width=" + width;
}
