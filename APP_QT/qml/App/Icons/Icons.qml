// Icons.qml
// Central registry of icon resource paths.
//
// Registered through the Qt 5.12-compatible qmldir singleton module under the URI "App.Icons".
// Centralising the paths means a rename/relocation of the icons/ folder is a
// one-line change here instead of a project-wide find/replace.
//
// Usage:
//     import App.Icons
//     AppIcon { source: Icons.cellular }

pragma Singleton

import QtQuick 2.12

QtObject {
    readonly property string base: "qrc:/icons_png/"

    // status bar
    readonly property url signalBars: base + "signal.png"

    // quick-setting toggles
    readonly property url cellular:   base + "cellular.png"
    readonly property url bluetooth:  base + "bluetooth.png"
    readonly property url notification: base + "bell-off.png"
    readonly property url hotspot:    base + "hotspot.png"

    // sliders
    readonly property url volume:     base + "volume.png"
    readonly property url brightness: base + "brightness.png"

    // media transport
    readonly property url previous:   base + "prev.png"
    readonly property url play:       base + "play.png"
    readonly property url pause:      base + "pause.png"
    readonly property url next:       base + "next.png"

    // navigation rail
    readonly property url nav:        base + "nav.png"
    readonly property url music:      base + "music.png"
    readonly property url car:        base + "car.png"
    readonly property url menu:       base + "menu.png"

    // theme toggle
    readonly property url sun:        base + "brightness.png"
    readonly property url moon:       base + "moon.png"

    // control page
    readonly property url lock:       base + "lock.png"
    readonly property url unlock:     base + "unlock.png"
    readonly property url fuel:       base + "fuel.png"
    readonly property url trunk:      base + "trunk.png"
    readonly property url steering:   base + "steering.png"
    readonly property url seat:       base + "seat.png"
    readonly property url fan:        base + "fan.png"
    readonly property url defrost:    base + "defrost.png"
    readonly property url infinity:   base + "infinity.png"
    readonly property url bulb:       base + "bulb.png"
    readonly property url warning:    base + "warning.png"
    readonly property url chevronUp:   base + "chevron-up.png"
    readonly property url chevronDown: base + "chevron-down.png"

    // home / weather page (mono, tinted)
    readonly property url home:       base + "home.png"
    readonly property url briefcase:  base + "briefcase.png"
    readonly property url back:       base + "arrow-left.png"
    readonly property url more:       base + "dots.png"

    // energy / settings (mono, tinted)
    readonly property url battery:    base + "battery.png"
    readonly property url bolt:       base + "bolt.png"
    readonly property url leaf:       base + "leaf.png"
    readonly property url road:       base + "road.png"
    readonly property url globe:      base + "globe.png"
    readonly property url ruler:      base + "ruler.png"
    readonly property url info:       base + "info.png"
    readonly property url shield:     base + "shield.png"

    // weather icons (full colour — render with a plain Image, not AppIcon)
    readonly property url wSun:       base + "w-sun.png"
    readonly property url wCloud:     base + "w-cloud.png"
    readonly property url wPartly:    base + "w-partly.png"
    readonly property url wRain:      base + "w-rain.png"
    readonly property url wStorm:     base + "w-storm.png"

    // music page (mono, tinted)
    readonly property url search:      base + "search.png"
    readonly property url heartOutline: base + "heart-outline.png"
    readonly property url repeat:      base + "repeat.png"
    readonly property url queue:       base + "queue.png"
    readonly property url person:      base + "person.png"

    // music card art (full colour — render with a plain Image)
    readonly property url cHeart:    base + "c-heart.png"
    readonly property url cWave:     base + "c-wave.png"
    readonly property url cStar:     base + "c-star.png"
    readonly property url cDiscover: base + "c-discover.png"

    // illustrations
    readonly property url carTopView:  "qrc:/images/car.png"
    readonly property url carTopViewH: "qrc:/images/car.png"
    readonly property url albumCover:  "qrc:/images/album_cover.png"
}
