/* Author: Yuriy Kuzin
 * Unpacks zip files (the Android platform-tools come as one).
 */
#ifndef ZIPARCHIVE_H
#define ZIPARCHIVE_H

#include <QString>

// Qt reads no zip files of its own (only privately), so this does: stored and deflated
// entries (zlib), the Unix permissions and symbolic links a zip made on Unix keeps.
// Not Zip64, not encrypted - the zips of Android's tools are neither.
namespace ZipArchive {

// Unpacks every entry of the zip at zipPath under destDir (made where missing).
// An entry that would land outside destDir (an absolute name, "..") fails the whole zip.
// return: empty when done, else why not (what was unpacked by then stays)
QString extract(const QString &zipPath, const QString &destDir);

} // namespace ZipArchive

#endif // ZIPARCHIVE_H
