// SPDX-License-Identifier: GPL-3.0-or-later

#include "itemtagstests.h"

#include "tests/test_utils.h"

namespace {

QString testTag(int i)
{
    return "TAG_&" + QString::number(i);
}

// Tag name "TAG_;;B" serialized by the old code (the escaped ";;" is ";\\;").
QString legacyTag()
{
    return QStringLiteral("TAG_;\\;B");
}

QStringList expectedUserTags()
{
    return ItemTagsTests::testTags() << QStringLiteral("TAG_;;B");
}

} // namespace

ItemTagsTests::ItemTagsTests(const TestInterfacePtr &test, QObject *parent)
    : QObject(parent)
    , m_test(test)
{
    setProperty("CopyQ_test_id", QStringLiteral("itemtags"));
    const QVariantMap settings{
        {QStringLiteral("tags"), ItemTagsTests::testTags() << legacyTag()}
    };
    setProperty("CopyQ_test_settings", settings);
}

QStringList ItemTagsTests::testTags()
{
    return QStringList()
            << testTag(1)
            << testTag(2)
            << testTag(3)
            << testTag(4)
            << testTag(5)
            << QStringLiteral("TAG_;")
            << QStringLiteral("TAG_\\");
}

void ItemTagsTests::initTestCase()
{
    TEST(m_test->initTestCase());
}

void ItemTagsTests::cleanupTestCase()
{
    TEST(m_test->cleanupTestCase());
}

void ItemTagsTests::init()
{
    TEST(m_test->init());
}

void ItemTagsTests::cleanup()
{
    TEST( m_test->cleanup() );
}

void ItemTagsTests::userTags()
{
    RUN("-e" << "plugins.itemtags.userTags",
        QString(expectedUserTags().join("\n") + "\n").toUtf8());
}

void ItemTagsTests::keepSemicolonsAfterSavingPreferences()
{
#ifdef Q_OS_MAC
    SKIP("Can't focus configuration widgets on OS X");
#endif

    const auto expected = QString(expectedUserTags().join("\n") + "\n").toUtf8();
    RUN("-e" << "plugins.itemtags.userTags", expected);

    // Tags are saved only if their page in Preferences was shown.
    // Select "Items" in the list of pages, then "Tags" in the list of plugins.
    KEYS("Ctrl+P" << configurationDialogId);
    KEYS(configurationDialogId << ":Items" << "SHIFT+TAB");
    KEYS("focus:listWidgetItems" << ":Tags");
    KEYS("focus:listWidgetItems" << "TAB" << "focus:tableWidget");

    // Add a tag with a style sheet that ends with a semicolon.
    KEYS("focus:tableWidget" << "CTRL+END" << "HOME"
        << "F2" << ":Issue" << "TAB" << "F2" << ":^issue$" << "TAB" << "F2" << ":color: red;" << "ENTER");
    KEYS("focus:tableWidget" << "ENTER" << clipboardBrowserId);

    // Verify the stored settings, not just the ones in memory.
    TEST( m_test->stopServer() );
    TEST( m_test->startServer() );
    RUN("-e" << "plugins.itemtags.userTags", QString(expected + "Issue\n").toUtf8());

    // Fields are stored separated with ";;" and a semicolon at the end of
    // a field (or after another semicolon) is escaped with a backslash.
    RUN("-e" << R"(
        var s = new Settings(info('config'));
        s.beginGroup('Plugins');
        s.beginGroup('itemtags');
        var backslash = String.fromCharCode(92);
        var expected = 'Issue;;;;;;color: red' + backslash + ';;;^issue$;;';
        s.value('tags').indexOf(expected) != -1
        )",
        "true\n");
}

void ItemTagsTests::tag()
{
    const QString tab1 = testTab(1);
    const Args args = Args() << "tab" << tab1;
    RUN(args << "-e" << "plugins.itemtags.tags(0)", "");
    RUN(args << "add" << "A" << "B" << "C", "");
    RUN(args << "-e" << "plugins.itemtags.tags(0)", "");
    RUN(args << "-e" << "plugins.itemtags.tags(1)", "");
    RUN(args << "-e" << "plugins.itemtags.tags(2)", "");
    RUN(args << "-e" << "plugins.itemtags.tags(3)", "");
    RUN(args << "size", "3\n");

    RUN(args << "-e" << "plugins.itemtags.tag('x', 0)", "");
    RUN(args << "-e" << "plugins.itemtags.tags(0)", "x\n");
    RUN(args << "-e" << "plugins.itemtags.hasTag('x', 0)", "true\n");
    RUN(args << "-e" << "plugins.itemtags.hasTag('y', 0)", "false\n");
    RUN(args << "-e" << "plugins.itemtags.tags(1)", "");
    RUN(args << "-e" << "plugins.itemtags.hasTag('x', 1)", "false\n");
    RUN(args << "-e" << "plugins.itemtags.hasTag('y', 1)", "false\n");
    RUN(args << "-e" << "plugins.itemtags.tags(2)", "");
    RUN(args << "-e" << "plugins.itemtags.hasTag('x', 2)", "false\n");
    RUN(args << "-e" << "plugins.itemtags.hasTag('y', 2)", "false\n");
    RUN(args << "-e" << "plugins.itemtags.tags(3)", "");
    RUN(args << "-e" << "plugins.itemtags.hasTag('x', 3)", "false\n");
    RUN(args << "-e" << "plugins.itemtags.hasTag('y', 3)", "false\n");
    RUN(args << "size", "3\n");

    RUN(args << "-e" << "plugins.itemtags.tag('y', 0, 1)", "");
    RUN(args << "-e" << "plugins.itemtags.tags(0)", "x\ny\n");
    RUN(args << "-e" << "plugins.itemtags.hasTag('x', 0)", "true\n");
    RUN(args << "-e" << "plugins.itemtags.hasTag('y', 0)", "true\n");
    RUN(args << "-e" << "plugins.itemtags.tags(1)", "y\n");
    RUN(args << "-e" << "plugins.itemtags.hasTag('x', 1)", "false\n");
    RUN(args << "-e" << "plugins.itemtags.hasTag('y', 1)", "true\n");
    RUN(args << "-e" << "plugins.itemtags.tags(2)", "");
    RUN(args << "-e" << "plugins.itemtags.hasTag('x', 2)", "false\n");
    RUN(args << "-e" << "plugins.itemtags.hasTag('y', 2)", "false\n");
    RUN(args << "-e" << "plugins.itemtags.tags(3)", "");
    RUN(args << "-e" << "plugins.itemtags.hasTag('x', 3)", "false\n");
    RUN(args << "-e" << "plugins.itemtags.hasTag('y', 3)", "false\n");
    RUN(args << "size", "3\n");

    RUN(args << "-e" << "plugins.itemtags.tag('z', 2, 3, 4)", "");
    RUN(args << "-e" << "plugins.itemtags.tags(0)", "x\ny\n");
    RUN(args << "-e" << "plugins.itemtags.hasTag('x', 0)", "true\n");
    RUN(args << "-e" << "plugins.itemtags.hasTag('y', 0)", "true\n");
    RUN(args << "-e" << "plugins.itemtags.hasTag('z', 0)", "false\n");
    RUN(args << "-e" << "plugins.itemtags.tags(1)", "y\n");
    RUN(args << "-e" << "plugins.itemtags.hasTag('x', 1)", "false\n");
    RUN(args << "-e" << "plugins.itemtags.hasTag('y', 1)", "true\n");
    RUN(args << "-e" << "plugins.itemtags.hasTag('z', 1)", "false\n");
    RUN(args << "-e" << "plugins.itemtags.tags(2)", "z\n");
    RUN(args << "-e" << "plugins.itemtags.hasTag('x', 2)", "false\n");
    RUN(args << "-e" << "plugins.itemtags.hasTag('y', 2)", "false\n");
    RUN(args << "-e" << "plugins.itemtags.hasTag('z', 2)", "true\n");
    RUN(args << "-e" << "plugins.itemtags.tags(3)", "");
    RUN(args << "-e" << "plugins.itemtags.hasTag('x', 3)", "false\n");
    RUN(args << "-e" << "plugins.itemtags.hasTag('y', 3)", "false\n");
    RUN(args << "-e" << "plugins.itemtags.hasTag('z', 3)", "false\n");
    RUN(args << "size", "3\n");
}

void ItemTagsTests::untag()
{
    const QString tab1 = testTab(1);
    const Args args = Args() << "tab" << tab1;
    RUN(args << "-e" << "plugins.itemtags.tags(0)", "");
    RUN(args << "add" << "A" << "B" << "C", "");
    RUN(args << "-e" << "plugins.itemtags.tag('x', 0, 1)", "");
    RUN(args << "-e" << "plugins.itemtags.tag('y', 1, 2)", "");
    RUN(args << "-e" << "plugins.itemtags.tags(0)", "x\n");
    RUN(args << "-e" << "plugins.itemtags.tags(1)", "x\ny\n");
    RUN(args << "-e" << "plugins.itemtags.tags(2)", "y\n");

    RUN(args << "-e" << "plugins.itemtags.untag('x', 1)", "");
    RUN(args << "-e" << "plugins.itemtags.tags(0)", "x\n");
    RUN(args << "-e" << "plugins.itemtags.tags(1)", "y\n");
    RUN(args << "-e" << "plugins.itemtags.tags(2)", "y\n");

    RUN(args << "-e" << "plugins.itemtags.untag('y', 1, 2)", "");
    RUN(args << "-e" << "plugins.itemtags.tags(0)", "x\n");
    RUN(args << "-e" << "plugins.itemtags.tags(1)", "");
    RUN(args << "-e" << "plugins.itemtags.tags(2)", "");
}

void ItemTagsTests::clearTags()
{
    const QString tab1 = testTab(1);
    const Args args = Args() << "tab" << tab1;
    RUN(args << "-e" << "plugins.itemtags.tags(0)", "");
    RUN(args << "add" << "A" << "B" << "C", "");
    RUN(args << "-e" << "plugins.itemtags.tag('x', 0, 1)", "");
    RUN(args << "-e" << "plugins.itemtags.tag('y', 1, 2)", "");
    RUN(args << "-e" << "plugins.itemtags.tags(0)", "x\n");
    RUN(args << "-e" << "plugins.itemtags.tags(1)", "x\ny\n");
    RUN(args << "-e" << "plugins.itemtags.tags(2)", "y\n");

    RUN(args << "-e" << "plugins.itemtags.clearTags(1)", "");
    RUN(args << "-e" << "plugins.itemtags.tags(0)", "x\n");
    RUN(args << "-e" << "plugins.itemtags.tags(1)", "");
    RUN(args << "-e" << "plugins.itemtags.tags(2)", "y\n");

    RUN(args << "-e" << "plugins.itemtags.tag('a', 1, 2)", "");
    RUN(args << "-e" << "plugins.itemtags.tags(0)", "x\n");
    RUN(args << "-e" << "plugins.itemtags.tags(1)", "a\n");
    RUN(args << "-e" << "plugins.itemtags.tags(2)", "a\ny\n");

    RUN(args << "-e" << "plugins.itemtags.clearTags(0, 2)", "");
    RUN(args << "-e" << "plugins.itemtags.tags(0)", "");
    RUN(args << "-e" << "plugins.itemtags.tags(1)", "a\n");
    RUN(args << "-e" << "plugins.itemtags.tags(2)", "");
}

void ItemTagsTests::searchTags()
{
    const QString tab1 = testTab(1);
    const Args args = Args() << "tab" << tab1;
    RUN(args << "-e" << "plugins.itemtags.tags(0)", "");
    RUN(args << "add" << "A" << "B" << "C", "");
    RUN(args << "-e" << "plugins.itemtags.tag('tag1', 0, 1)", "");
    RUN(args << "-e" << "plugins.itemtags.tag('tag2', 1, 2)", "");
    RUN(args << "-e" << "plugins.itemtags.tag('tag3', 2)", "");
    RUN(args << "-e" << "plugins.itemtags.tags(0)", "tag1\n");
    RUN(args << "-e" << "plugins.itemtags.tags(1)", "tag1\ntag2\n");
    RUN(args << "-e" << "plugins.itemtags.tags(2)", "tag2\ntag3\n");

    KEYS("RIGHT");
    KEYS("t" << "a" << "g" << "1");
    KEYS("TAB" << "CTRL+A");
    TEST_SELECTED(tab1 + " 0 0 1\n");

    KEYS("ESCAPE");
    KEYS("t" << "a" << "g" << "2");
    KEYS("TAB" << "CTRL+A");
    TEST_SELECTED(tab1 + " 1 1 2\n");

    KEYS("ESCAPE");
    KEYS("t" << "a" << "g" << "3");
    KEYS("TAB" << "CTRL+A");
    TEST_SELECTED(tab1 + " 2 2\n");
}

void ItemTagsTests::tagSelected()
{
    const auto script = R"(
        setCommands([{
            name: 'Add Tag x',
            inMenu: true,
            shortcuts: ['Ctrl+F1'],
            cmd: 'copyq: plugins.itemtags.tag("x")'
          },
          {
            name: 'Add Tag y',
            inMenu: true,
            shortcuts: ['Ctrl+F2'],
            cmd: 'copyq: plugins.itemtags.tag("y")'
          }])
        )";
    RUN(script, "");

    RUN("add" << "A" << "B" << "C", "");
    KEYS("CTRL+F1");
    WAIT_ON_OUTPUT("plugins.itemtags.tags(0)", "x\n");
    RUN("plugins.itemtags.tags(1)", "");
    RUN("plugins.itemtags.tags(2)", "");

    RUN("selectItems(0,1)", "true\n");
    KEYS("CTRL+F2");
    WAIT_ON_OUTPUT("plugins.itemtags.tags(0)", "x\ny\n");
    RUN("plugins.itemtags.tags(1)", "y\n");
    RUN("plugins.itemtags.tags(2)", "");
}

void ItemTagsTests::untagSelected()
{
    const auto script = R"(
        setCommands([{
            name: 'Remove Tag x',
            inMenu: true,
            shortcuts: ['Ctrl+F1'],
            cmd: 'copyq: plugins.itemtags.untag("x")'
        }])
        )";
    RUN(script, "");

    RUN("add" << "A" << "B" << "C", "");
    RUN("plugins.itemtags.tag('x', 0, 2)", "");
    RUN("plugins.itemtags.tag('y', 1, 2)", "");
    RUN("plugins.itemtags.tags(0)", "x\n");

    RUN("selectItems(0,1,2)", "true\n");
    KEYS("CTRL+F1");
    WAIT_ON_OUTPUT("plugins.itemtags.tags(0)", "");
    RUN("plugins.itemtags.tags(1)", "y\n");
    RUN("plugins.itemtags.tags(2)", "y\n");
}

void ItemTagsTests::toggleLastTagHidesTagActions()
{
    const auto toggleTagScript = [](const QString &tagName) {
        return QStringLiteral(
            "(plugins.itemtags.hasTag('%1') ? plugins.itemtags.untag : plugins.itemtags.tag)('%1')"
        ).arg(tagName);
    };
    const QString toggleTag1Script = toggleTagScript(testTag(1));
    const QString toggleTag2Script = toggleTagScript(testTag(2));
    const auto tagActionsVisible = QStringLiteral(
        "print(callPlugin('itemtests', 'toolBarHasAction', 'Remove a Tag')"
        " + ',' + callPlugin('itemtests', 'toolBarHasAction', 'Clear all tags'))"
    );

    RUN("add" << "A", "");
    RUN("selectItems(0)", "true\n");

    RUN("-e" << toggleTag1Script, "");
    WAIT_ON_OUTPUT(tagActionsVisible, "true,true");

    RUN("-e" << toggleTag2Script, "");
    RUN("-e" << toggleTag1Script, "");
    WAIT_ON_OUTPUT("plugins.itemtags.tags(0)", testTag(2) + "\n");
    WAIT_ON_OUTPUT(tagActionsVisible, "true,true");

    RUN("-e" << toggleTag2Script, "");
    WAIT_ON_OUTPUT("plugins.itemtags.tags(0)", "");
    WAIT_ON_OUTPUT(tagActionsVisible, "false,false");
}
