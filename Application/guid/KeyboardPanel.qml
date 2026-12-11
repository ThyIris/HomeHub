import QtQuick
import QtQuick.VirtualKeyboard
import QtQuick.VirtualKeyboard.Settings

Item {
    id: root
    width: parent ? parent.width : 0
    height: parent ? parent.height : 0

    // =================================================================
    // ★ 使用说明（为什么这个文件长这样）：
    //
    // 【改造前的写法】
    //   以前 InputPanel 直接写在这里，VirtualKeyboardSettings（样式、
    //   语言列表）是在 InputPanel 自己的 Component.onCompleted 里才改的。
    //
    // 【改造前的后果】
    //   1. 键盘面板已经按“默认配置”建好了，你再改 styleName /
    //      activeLocales，它只能现场推倒重建布局和输入法。
    //      重建的那几拍里按任何键，内核里的输入法正处于
    //      卸载状态，日志就骂：input method is not set。
    //   2. 更糟的是：如果当前 locale（语言环境）不在 activeLocales
    //      列表里，它对应的输入法会被直接卸载，键盘变成一块
    //      按了没反应的死屏幕。板子上没设 LANG 时 locale 就是 C，
    //      正好踩中这一条。
    //
    // 【现在的做法】
    //   先把所有设置落定（下面的内容），最后一行 loader.active = true
    //   才让 Loader 把 InputPanel 创建出来。键盘从出生起配置就是对的，
    //   不存在“运行中重建”，也不存在“语言没装”。
    // =================================================================
    Component.onCompleted: {
        // --- 第一步：样式与候选栏（必须在 InputPanel 出生前设好） ---
        VirtualKeyboardSettings.styleName = "retro"
        VirtualKeyboardSettings.wordCandidateList.alwaysVisible = true

        // --- 第二步：确认键盘要用哪种语言（locale） ---
        // 这一段全是防御：只要 locale 最终落在可用范围内，
        // “input method is not set” 就无从而来。
        var raw = VirtualKeyboardSettings.locale
        var cur = raw

        // locale 可能带编码后缀（zh_CN.UTF-8），输入法只认 zh_CN 这种名字
        if (cur) {
            var dot = cur.indexOf(".")
            if (dot > 0)
                cur = cur.substring(0, dot)
        }

        // 旧代码完全没管 locale，板上没设 LANG 时它就是 C / POSIX，
        // 这种“语言”没有任何输入法可用，按键只能报 input method is not set。
        // 这里给它换回英文。
        if (!cur || cur === "C" || cur === "POSIX")
            cur = "en_US"

        // 双保险：当前 locale 若不在键盘支持的列表里（板端插件裁剪过），
        // 同样没有输入法。退到英文；英文也没有就用列表里第一个可用的。
        var avail = VirtualKeyboardSettings.availableLocales
        if (avail && avail.length > 0 && avail.indexOf(cur) < 0)
            cur = (avail.indexOf("en_US") >= 0) ? "en_US" : avail[0]

        // 只有名字真的变了才写回，避免无谓地重载输入法（旧代码每次都写）
        if (cur !== raw)
            VirtualKeyboardSettings.locale = cur

        // --- 第三步：限制可用语言列表，并确保当前语言在列表里 ---
        var locales = ["zh_CN", "en_US"]
        // 关键：当前 locale 必须留在 activeLocales 里。
        // 旧代码硬编码列表，一旦当前语言不在里面，它的输入法会被
        // 直接卸载 → 键盘活着但按不了（input method is not set）。
        if (locales.indexOf(cur) < 0)
            locales.push(cur)

        VirtualKeyboardSettings.activeLocales = locales

        // --- 第四步：全部设置好了，现在才允许创建键盘面板 ---
        // 旧代码里 InputPanel 一上来就创建，设置全是事后补的；
        // 现在这一行是整个文件的重心：先配置后出生。
        loader.active = true
    }

    // Loader 是延迟创建的工具：active=false 时不创建内容。
    // 【改造前】InputPanel 直接写在页面上，一加载就出生，配置只能事后补。
    //【改造后】先用 Component.onCompleted 把所有设置做完，再把 active 打开，
    //           InputPanel 出生时配置已经就位，不需要运行中重建。
    Loader {
        id: loader
        anchors.fill: parent
        active: false          // 初始不创建；由上面最后一步打开
        asynchronous: false

        sourceComponent: InputPanel {
            id: inputPanel
            anchors.fill: parent
            focus: false   // 键盘自己绝不拿焦点（拿了焦点按键就没地方送）
            // 【改造前】这里写 visible: Qt.inputMethod.visible
            //【后果】输入法的 visible 状态在嵌入式上经常和实际不同步，
            //         出现“容器显示了、键盘却因为 visible=false 不画”。
            //【改造后】不绑这个属性，容器见不见完全由 C++ 侧的 HubKeyboard
            //           统一控制，状态只有一个主人，不会打架。
            z: 1

            Component.onCompleted: {
                // 这里只改“形状”不改“配置”：设计宽高比改扁，按键预览气泡
                // 关掉。形状属性不影响输入法的加载，所以放在出生后改是安全的
                // （语言/样式这类“配置”必须在出生前，上面已经做了）。
                if (keyboard && keyboard.style) {
                    keyboard.style.keyboardDesignWidth = 2560
                    keyboard.style.keyboardDesignHeight = 625
                    keyboard.style.characterPreviewDelegate = null
                }
            }
        }
    }
}