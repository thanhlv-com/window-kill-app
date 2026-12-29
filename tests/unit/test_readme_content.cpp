#include "test_runner.hpp"

#include <array>
#include <cstddef>
#include <string>
#include <string_view>

#include "core/readme_content.hpp"

using core::buildBilingualReadmeUtf8Bytes;
using core::buildSiblingReadmePath;

namespace {

constexpr std::array<std::string_view, 12> kRequiredReadmeTopics = {
    u8"[F1]",
    u8"[F2]",
    u8"[F11]",
    u8"Desktop\\image\\",
    u8"Virtual Desktops",
    u8"System Tray",
    u8"Deep Freeze",
    u8"Shadow Defender",
    u8"Toolwiz Time Freeze",
    u8"Task Manager",
    u8"End Task",
    u8"Administrator"
};

void expectContainsAllTopics(std::string_view section) {
    for (std::string_view topic : kRequiredReadmeTopics) {
        EXPECT_TRUE(section.find(topic) != std::string_view::npos);
    }
}

}  // namespace

TEST_CASE(ReadmeContent_StartsWithUtf8BomAndUsesCrlfOnly) {
    const std::string content = buildBilingualReadmeUtf8Bytes();

    EXPECT_TRUE(content.size() > 100);
    EXPECT_EQ(static_cast<unsigned char>(content[0]), static_cast<unsigned char>(0xEF));
    EXPECT_EQ(static_cast<unsigned char>(content[1]), static_cast<unsigned char>(0xBB));
    EXPECT_EQ(static_cast<unsigned char>(content[2]), static_cast<unsigned char>(0xBF));

    // Every LF must be immediately preceded by CR (strict CRLF for Win10 1507+ Notepad).
    size_t lineFeedCount = 0;

    for (size_t index = 0; index < content.size(); ++index) {
        if (content[index] == '\n') {
            ++lineFeedCount;
            EXPECT_TRUE(index > 0 && content[index - 1] == '\r');
        }
    }

    EXPECT_TRUE(lineFeedCount > 20);
    EXPECT_EQ(content[content.size() - 2], '\r');
    EXPECT_EQ(content[content.size() - 1], '\n');
}

TEST_CASE(ReadmeContent_PlacesVietnameseFirstAndEnglishSecondWithCoreTopics) {
    const std::string content = buildBilingualReadmeUtf8Bytes();

    const size_t vietnameseHeader = content.find(u8"HƯỚNG DẪN SỬ DỤNG");
    const size_t englishHeader = content.find(u8"USER GUIDE");

    EXPECT_TRUE(vietnameseHeader != std::string::npos);
    EXPECT_TRUE(englishHeader != std::string::npos);
    EXPECT_TRUE(vietnameseHeader < englishHeader);

    const std::string_view contentView(content);
    const std::string_view vietnameseSection =
        contentView.substr(vietnameseHeader, englishHeader - vietnameseHeader);
    const std::string_view englishSection = contentView.substr(englishHeader);

    expectContainsAllTopics(vietnameseSection);
    expectContainsAllTopics(englishSection);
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
