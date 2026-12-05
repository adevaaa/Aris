/****************************************************************************
Copyright (c) 2010 cocos2d-x.org

http://www.cocos2d-x.org

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
****************************************************************************/
#include "CCFileUtilsAndroid.h"
#include "support/zip_support/ZipUtils.h"
#include "support/zip_support/unzip.h"
#include "platform/CCCommon.h"
#include "jni/Java_org_cocos2dx_lib_Cocos2dxHelper.h"
#include <sys/stat.h>
#include <sys/types.h>
#include <stdio.h>
#include <set>

using namespace std;

NS_CC_BEGIN

// record the zip on the resource path
static ZipFile *s_pZipFile = NULL;

// arsip eksternal (NarutoAris.zip), dibaca langsung tanpa ekstrak
static ZipFile *s_pArchiveZip = NULL;

// Cari nama entri di arsip: persis, atau dengan awalan "Resources/".
static bool findArchiveKey(const std::string& rel, std::string& key)
{
    if (!s_pArchiveZip || rel.empty() || rel[0] == '/')
        return false;

    std::string name = rel;
    if (name.compare(0, 2, "./") == 0)
        name.erase(0, 2);

    if (s_pArchiveZip->fileExists(name))
    {
        key = name;
        return true;
    }
    std::string withRes = "Resources/" + name;
    if (s_pArchiveZip->fileExists(withRes))
    {
        key = withRes;
        return true;
    }
    return false;
}

bool CCFileUtilsAndroid::openArchive(const std::string& zipPath)
{
    if (s_pArchiveZip)
        return true;

    // pastikan berkas ada dan benar-benar zip yang valid sebelum dipakai
    unzFile probe = unzOpen(zipPath.c_str());
    if (!probe)
    {
        CCLOG("[Aris] %s tidak ada / bukan zip yang valid", zipPath.c_str());
        return false;
    }
    unzClose(probe);

    // filter kosong: semua entri bisa diakses
    s_pArchiveZip = new ZipFile(zipPath, "");
    CCLOG("[Aris] membaca langsung dari %s (tanpa ekstrak)", zipPath.c_str());
    return true;
}

bool CCFileUtilsAndroid::hasArchive()
{
    return s_pArchiveZip != NULL;
}

bool CCFileUtilsAndroid::archiveFileExists(const std::string& relPath)
{
    std::string key;
    return findArchiveKey(relPath, key);
}

std::string CCFileUtilsAndroid::archiveFileToCache(const std::string& relPath)
{
    std::string key;
    if (!findArchiveKey(relPath, key))
        return "";

    std::string base = CCFileUtils::sharedFileUtils()->getWritablePath();
    if (base.empty())
        return "";
    base += "aris_cache/";

    std::string name = relPath;
    if (name.compare(0, 2, "./") == 0)
        name.erase(0, 2);
    const std::string dest = base + name;

    // sudah diperiksa/disalin pada sesi ini: pakai langsung (hindari membaca ulang seluruh file)
    static std::set<std::string> s_done;
    if (s_done.find(dest) != s_done.end())
        return dest;

    // sudah ada di cache dengan ukuran sama?
    unsigned long size = 0;
    unsigned char* data = s_pArchiveZip->getFileData(key, &size);
    if (!data)
        return "";

    struct stat st;
    if (stat(dest.c_str(), &st) == 0 && (unsigned long)st.st_size == size)
    {
        delete[] data;
        s_done.insert(dest);
        return dest;
    }

    // buat folder bertingkat (mkdir -p)
    for (size_t i = 1; i < dest.size(); ++i)
    {
        if (dest[i] == '/')
        {
            const std::string part = dest.substr(0, i);
            if (stat(part.c_str(), &st) != 0)
                mkdir(part.c_str(), 0777);
        }
    }

    bool ok = false;
    FILE* fp = fopen(dest.c_str(), "wb");
    if (fp)
    {
        ok = fwrite(data, 1, size, fp) == size;
        fclose(fp);
    }
    delete[] data;
    if (!ok)
    {
        CCLOG("[Aris] gagal menyalin %s ke cache", relPath.c_str());
        return "";
    }
    s_done.insert(dest);
    return dest;
}

CCFileUtils* CCFileUtils::sharedFileUtils()
{
    if (s_sharedFileUtils == NULL)
    {
        s_sharedFileUtils = new CCFileUtilsAndroid();
        s_sharedFileUtils->init();
        std::string resourcePath = getApkPath();
        s_pZipFile = new ZipFile(resourcePath, "assets/");
    }
    return s_sharedFileUtils;
}

CCFileUtilsAndroid::CCFileUtilsAndroid()
{
}

CCFileUtilsAndroid::~CCFileUtilsAndroid()
{
    CC_SAFE_DELETE(s_pZipFile);
    CC_SAFE_DELETE(s_pArchiveZip);
}

bool CCFileUtilsAndroid::init()
{
    m_strDefaultResRootPath = "assets/";
    return CCFileUtils::init();
}

bool CCFileUtilsAndroid::isFileExist(const std::string& strFilePath)
{
    if (0 == strFilePath.length())
    {
        return false;
    }

    bool bFound = false;
    
    // Check whether file exists in apk.
    if (strFilePath[0] != '/')
    {
        std::string strPath = strFilePath;
        if (strPath.find(m_strDefaultResRootPath) != 0)
        {// Didn't find "assets/" at the beginning of the path, adding it.
            strPath.insert(0, m_strDefaultResRootPath);
        }

        if (s_pZipFile->fileExists(strPath))
        {
            bFound = true;
        }
        else if (s_pArchiveZip)
        {
            // tidak ada di APK: cari di arsip eksternal (NarutoAris.zip)
            std::string key;
            bFound = findArchiveKey(strFilePath, key);
        }
    }
    else
    {
        FILE *fp = fopen(strFilePath.c_str(), "r");
        if(fp)
        {
            bFound = true;
            fclose(fp);
        }
    }
    return bFound;
}

bool CCFileUtilsAndroid::isAbsolutePath(const std::string& strPath)
{
    // On Android, there are two situations for full path.
    // 1) Files in APK, e.g. assets/path/path/file.png
    // 2) Files not in APK, e.g. /data/data/org.cocos2dx.hellocpp/cache/path/path/file.png, or /sdcard/path/path/file.png.
    // So these two situations need to be checked on Android.
    if (strPath[0] == '/' || strPath.find(m_strDefaultResRootPath) == 0)
    {
        return true;
    }
    return false;
}


unsigned char* CCFileUtilsAndroid::getFileData(const char* pszFileName, const char* pszMode, unsigned long * pSize)
{    
    return doGetFileData(pszFileName, pszMode, pSize, false);
}

unsigned char* CCFileUtilsAndroid::getFileDataForAsync(const char* pszFileName, const char* pszMode, unsigned long * pSize)
{
    return doGetFileData(pszFileName, pszMode, pSize, true);
}

unsigned char* CCFileUtilsAndroid::doGetFileData(const char* pszFileName, const char* pszMode, unsigned long * pSize, bool forAsync)
{
    unsigned char * pData = 0;
    
    if ((! pszFileName) || (! pszMode) || 0 == strlen(pszFileName))
    {
        return 0;
    }
    
    string fullPath = fullPathForFilename(pszFileName);
    
    if (fullPath[0] != '/')
    {
        if (forAsync)
        {
            pData = s_pZipFile->getFileData(fullPath.c_str(), pSize, s_pZipFile->_dataThread);
        }
        else
        {
            pData = s_pZipFile->getFileData(fullPath.c_str(), pSize);
        }

        // tidak ada di APK: baca langsung dari arsip eksternal (NarutoAris.zip)
        if (!pData && s_pArchiveZip)
        {
            std::string key;
            if (findArchiveKey(fullPath, key))
            {
                if (forAsync)
                    pData = s_pArchiveZip->getFileData(key, pSize, s_pArchiveZip->_dataThread);
                else
                    pData = s_pArchiveZip->getFileData(key, pSize);
            }
        }
    }
    else
    {
        do
        {
            // read rrom other path than user set it
	        //CCLOG("GETTING FILE ABSOLUTE DATA: %s", pszFileName);
            FILE *fp = fopen(fullPath.c_str(), pszMode);
            CC_BREAK_IF(!fp);
            
            unsigned long size;
            fseek(fp,0,SEEK_END);
            size = ftell(fp);
            fseek(fp,0,SEEK_SET);
            pData = new unsigned char[size];
            size = fread(pData,sizeof(unsigned char), size,fp);
            fclose(fp);
            
            if (pSize)
            {
                *pSize = size;
            }
        } while (0);
    }
    
    if (! pData)
    {
        std::string msg = "Get data from file(";
        msg.append(pszFileName).append(") failed!");
        CCLOG("%s", msg.c_str());
    }
    
    return pData;
}

string CCFileUtilsAndroid::getWritablePath()
{
    // Fix for Nexus 10 (Android 4.2 multi-user environment)
    // the path is retrieved through Java Context.getCacheDir() method
    string dir("");
    string tmp = getFileDirectoryJNI();

    if (tmp.length() > 0)
    {
        dir.append(tmp).append("/");

        return dir;
    }
    else
    {
        return "";
    }
}

NS_CC_END
