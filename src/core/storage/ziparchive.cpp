/* Author: Yuriy Kuzin
 */
#include "ziparchive.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>

#include <zlib.h>

namespace {

const quint32 kEndOfDirectory = 0x06054b50;
const quint32 kDirectoryEntry = 0x02014b50;
const quint32 kLocalHeader = 0x04034b50;
const int kMadeOnUnix = 3;
const quint32 kTypeMask = 0170000;
const quint32 kSymlink = 0120000;

quint16 u16(const QByteArray &data, qint64 at)
{
    const uchar *p = reinterpret_cast<const uchar *>(data.constData()) + at;
    return quint16(p[0] | p[1] << 8);
}

quint32 u32(const QByteArray &data, qint64 at)
{
    return quint32(u16(data, at)) | quint32(u16(data, at + 2)) << 16;
}

//raw deflate (no zlib header), as zip keeps it
bool inflateRaw(const char *in, qint64 inSize, QByteArray *out)
{
    z_stream stream{};
    if (inflateInit2(&stream, -MAX_WBITS) != Z_OK)
        {
            return false;
        }
    stream.next_in = reinterpret_cast<Bytef *>(const_cast<char *>(in));
    stream.avail_in = uInt(inSize);
    stream.next_out = reinterpret_cast<Bytef *>(out->data());
    stream.avail_out = uInt(out->size());
    const int result = inflate(&stream, Z_FINISH);
    const bool whole = result == Z_STREAM_END && stream.total_out == uLong(out->size());
    inflateEnd(&stream);
    return whole;
}

//name of an entry that stays under the folder: relative, no ".." out of it
bool staysInside(const QString &name)
{
    if (name.isEmpty() || name.startsWith('/') || name.contains('\\') || name.contains(':'))
        {
            return false;
        }
    const QString clean = QDir::cleanPath(name);
    return clean != ".." && !clean.startsWith("../");
}

//a folder on the way to the entry that is a link (made by an earlier entry): writing through it could land
//anywhere, as the link's target was checked only as written, not where it ends up
bool throughLink(const QDir &dest, const QString &name)
{
    const QStringList parts = QDir::cleanPath(name).split('/');
    QString path;
    for (int i = 0; i < parts.size() - 1; ++i)
        {
            path += (i ? "/" : "") + parts.at(i);
            if (QFileInfo(dest.filePath(path)).isSymLink())
                {
                    return true;
                }
        }
    return false;
}

} // namespace

namespace ZipArchive {

QString extract(const QString &zipPath, const QString &destDir)
{
    QFile file(zipPath);
    if (!file.open(QIODevice::ReadOnly))
        {
            return QCoreApplication::translate("ZipArchive", "Could not read %1: %2").arg(zipPath, file.errorString());
        }
    const QByteArray zip = file.readAll();
    const QString broken = QCoreApplication::translate("ZipArchive", "%1 is not a whole zip file").arg(zipPath);

    //the end record: last in the file, before a comment of up to 64 KB
    qint64 end = -1;
    for (qint64 at = zip.size() - 22; at >= 0 && at >= zip.size() - 22 - 0xffff; --at)
        {
            if (u32(zip, at) == kEndOfDirectory)
                {
                    end = at;
                    break;
                }
        }
    if (end < 0)
        {
            return broken;
        }
    const int count = u16(zip, end + 10);
    qint64 entry = u32(zip, end + 16);
    if (count == 0xffff || entry == 0xffffffff)
        {
            return QCoreApplication::translate("ZipArchive", "%1 is a Zip64 file, which cannot be unpacked here").arg(zipPath);
        }

    QDir dest(destDir);
    if (!dest.mkpath("."))
        {
            return QCoreApplication::translate("ZipArchive", "Could not make the folder %1").arg(destDir);
        }
    for (int i = 0; i < count; ++i)
        {
            if (entry + 46 > end || u32(zip, entry) != kDirectoryEntry)
                {
                    return broken;
                }
            const int madeOn = u16(zip, entry + 4) >> 8;
            const quint16 flags = u16(zip, entry + 8);
            const quint16 method = u16(zip, entry + 10);
            const quint32 crc = u32(zip, entry + 16);
            const qint64 packedSize = u32(zip, entry + 20);
            const qint64 size = u32(zip, entry + 24);
            const int nameLength = u16(zip, entry + 28);
            const int extraLength = u16(zip, entry + 30);
            const int commentLength = u16(zip, entry + 32);
            const quint32 mode = madeOn == kMadeOnUnix ? u32(zip, entry + 38) >> 16 : 0;
            const qint64 local = u32(zip, entry + 42);
            if (entry + 46 + nameLength > end)
                {
                    return broken;
                }
            const QString name = QString::fromUtf8(zip.mid(entry + 46, nameLength));
            entry += 46 + nameLength + extraLength + commentLength;

            if (!staysInside(name))
                {
                    return QCoreApplication::translate("ZipArchive", "%1 has an entry outside its folder: %2").arg(zipPath, name);
                }
            if (throughLink(dest, name))
                {
                    return QCoreApplication::translate("ZipArchive", "%1 has an entry outside its folder: %2").arg(zipPath, name);
                }
            const QString path = dest.filePath(QDir::cleanPath(name));
            if (name.endsWith('/'))
                {
                    if (!dest.mkpath(QDir::cleanPath(name)))
                        {
                            return QCoreApplication::translate("ZipArchive", "Could not make the folder %1").arg(path);
                        }
                    continue;
                }
            if (flags & 1)
                {
                    return QCoreApplication::translate("ZipArchive", "%1 is encrypted").arg(zipPath);
                }
            if (local + 30 > zip.size() || u32(zip, local) != kLocalHeader)
                {
                    return broken;
                }
            const qint64 data = local + 30 + u16(zip, local + 26) + u16(zip, local + 28);
            if (data + packedSize > zip.size())
                {
                    return broken;
                }
            QByteArray content;
            if (method == 0 && packedSize == size)
                {
                    content = zip.mid(data, size);
                }
            else if (method == 8)
                {
                    content.resize(size);
                    if (!inflateRaw(zip.constData() + data, packedSize, &content))
                        {
                            return QCoreApplication::translate("ZipArchive", "%1: %2 does not unpack").arg(zipPath, name);
                        }
                }
            else
                {
                    return QCoreApplication::translate("ZipArchive", "%1: %2 is packed in a way that cannot be unpacked here").arg(zipPath, name);
                }
            if (::crc32(0, reinterpret_cast<const Bytef *>(content.constData()), uInt(content.size())) != crc)
                {
                    return QCoreApplication::translate("ZipArchive", "%1: %2 is damaged (its checksum differs)").arg(zipPath, name);
                }

            dest.mkpath(QFileInfo(QDir::cleanPath(name)).path());
            QFile::remove(path);
            if ((mode & kTypeMask) == kSymlink)
                {
                    //the link's target, kept relative and inside the folder too; an absolute one ("/etc/x" joined
                    //to the link's folder would look inside) points anywhere
                    const QString target = QString::fromUtf8(content);
                    const bool relative = !target.isEmpty() && !target.startsWith('/') && !target.contains('\\')
                                          && !target.contains(':');
                    if (!relative || !staysInside(QFileInfo(QDir::cleanPath(name)).path() + "/" + target)
                            || !QFile::link(target, path))
                        {
                            return QCoreApplication::translate("ZipArchive", "%1: could not make the link %2 to %3").arg(zipPath, name, target);
                        }
                    continue;
                }
            QFile out(path);
            if (!out.open(QIODevice::WriteOnly) || out.write(content) != content.size())
                {
                    return QCoreApplication::translate("ZipArchive", "Could not write %1: %2").arg(path, out.errorString());
                }
            out.close();
            //programs (adb, fastboot) stay runnable
            if (mode & 0111)
                {
                    out.setPermissions(out.permissions() | QFile::ExeOwner | QFile::ExeUser | QFile::ExeGroup | QFile::ExeOther);
                }
        }
    return QString();
}

} // namespace ZipArchive
