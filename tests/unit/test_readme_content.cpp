#include "test_runner.hpp"

#include <string>

#include "core/readme_content.hpp"

using core::buildBilingualReadmeUtf8Bytes;
using core::buildSiblingReadmePath;

TEST_CASE(ReadmeContent_StartsWithUtf8BomAndUsesCrlfOnly) {
    const std::string content = buildBilingualReadmeUtf8Bytes();

    EXPECT_TRUE(content.size() > 100);
    EXPECT_EQ(static_cast<unsigned char>(content[0]), static_cast<unsigned char>(0xEF));
    EXPECT_EQ(static_cast<unsigned char>(content[1]), static_cast<unsigned char>(0xBB));
    EXPECT_EQ(static_cast<unsigned char>(content[2]), static_cast<unsigned char>(0xBF));

    // Every LF must be immediately preceded by CR (strict Windows CRLF for Win10 1507+ Notepad)
    size_t lfCount = 0;
    for (size_t i = 0; i < content.size(); ++i) {
        if (content[i] == '\n') {
            ++lfCount;
            EXPECT_TRUE(i > 0 && content[i - 1] == '\r');
        }
    }
    EXPECT_TRUE(lfCount > 20);
    EXPECT_EQ(content[content.size() - 2], '\r');
    EXPECT_EQ(content[content.size() - 1], '\n');
}

TEST_CASE(ReadmeContent_PlacesVietnameseFirstAndEnglishSecondWithCoreTopics) {
    const std::string content = buildBilingualReadmeUtf8Bytes();

    const size_t viHeader = content.find(u8"HƯỚNG DẪN SỬ DỤNG");
    const size_t enHeader = content.find(u8"USER GUIDE");

    EXPECT_TRUE(viHeader != std::string::npos);
    EXPECT_TRUE(enHeader != std::string::npos);
    EXPECT_TRUE(viHeader < enHeader);

    const std::string viSection = content.substr(viHeader, enHeader - viHeader);
    const std::string enSection = content.substr(enHeader);

    // Vietnamese section covers F1, F2, F11, Virtual Desktops, Desktop\image, UAC/fallback, System Tray, disk-freeze & Task Manager
    EXPECT_TRUE(viSection.find(u8"[F1]") != std::string::npos);
    EXPECT_TRUE(viSection.find(u8"[F2]") != std::string::npos);
    EXPECT_TRUE(viSection.find(u8"[F11]") != std::string::npos);
    EXPECT_TRUE(viSection.find(u8"Desktop\\image\\") != std::string::npos);
    EXPECT_TRUE(viSection.find(u8"Virtual Desktops") != std::string::npos);
    EXPECT_TRUE(viSection.find(u8"System Tray") != std::string::npos);
    EXPECT_TRUE(viSection.find(u8"Deep Freeze") != std::string::npos);
    EXPECT_TRUE(viSection.find(u8"Shadow Defender") != std::string::npos);
    EXPECT_TRUE(viSection.find(u8"Toolwiz Time Freeze") != std::string::npos);
    EXPECT_TRUE(viSection.find(u8"Task Manager") != std::string::npos);
    EXPECT_TRUE(viSection.find(u8"End Task") != std::string::npos);
    EXPECT_TRUE(viSection.find(u8"Administrator") != std::string::npos);

    // English section covers equivalent topics
    EXPECT_TRUE(enSection.find(u8"[F1]") != std::string::npos);
    EXPECT_TRUE(enSection.find(u8"[F2]") != std::string::npos);
    EXPECT_TRUE(enSection.find(u8"[F11]") != std::string::npos);
    EXPECT_TRUE(enSection.find(u8"Desktop\\image\\") != std::string::npos);
    EXPECT_TRUE(enSection.find(u8"Virtual Desktops") != std::string::npos);
    EXPECT_TRUE(enSection.find(u8"System Tray") != std::string::npos);
    EXPECT_TRUE(enSection.find(u8"Deep Freeze") != std::string::npos);
    EXPECT_TRUE(enSection.find(u8"Shadow Defender") != std::string::npos);
    EXPECT_TRUE(enSection.find(u8"Toolwiz Time Freeze") != std::string::npos);
    EXPECT_TRUE(enSection.find(u8"Task Manager") != std::string::npos);
    EXPECT_TRUE(enSection.find(u8"End Task") != std::string::npos);
    EXPECT_TRUE(enSection.find(u8"Administrator") != std::string::npos);
}

TEST_CASE(ReadmeContent_BuildsSiblingPathForStandardUnicodeAndEdgeCases) {
    EXPECT_EQ(
        buildSiblingReadmePath(L"D:\\Tools\\window-kill-app.exe"),
        std::wstring(L"D:\\Tools\\readme.txt"));

    EXPECT_EQ(
        buildSiblingReadmePath(L"C:\\Users\\Văn Thành\\My Apps\\window-kill-app.exe"),
        std::wstring(L"C:\\Users\\Văn Thành\\My Apps\\readme.txt"));

    EXPECT_EQ(
        buildSiblingReadmePath(L"C:\\window-kill-app.exe"),
        std::wstring(L"C:\\readme.txt"));

    EXPECT_EQ(
        buildSiblingReadmePath(L"C:/Portable/Tools/app.exe"),
        std::wstring(L"C:/Portable/Tools/readme.txt"));

    EXPECT_EQ(buildSiblingReadmePath(L"window-kill-app.exe"), std::wstring{});
    EXPECT_EQ(buildSiblingReadmePath(L""), std::wstring{});
}
