# J.A.R.V.I.S Gold for Linux

نسخهٔ مشترک ویندوز و لینوکس با Qt 6 و QML. هر دو سیستم‌عامل دقیقاً از رابط
تأییدشدهٔ `qml/Main.qml` استفاده می‌کنند.

## پیش‌نیازها

- Qt 6.5 یا جدیدتر: Quick، Quick Controls 2 و Network
- CMake 3.21 یا جدیدتر
- کامپایلر C++20
- کتابخانهٔ توسعهٔ X11 برای حالت Desktop در X11 (اختیاری)
- **XWayland برای اجرای AppImage روی سشن‌های Wayland** (اکثر توزیع‌های GNOME/KDE/Cinnamon به‌صورت پیش‌فرض دارند)

## ساخت

```bash
cmake -S linux -B build-linux -DCMAKE_BUILD_TYPE=Release
cmake --build build-linux -j
./build-linux/jarvis-gold
```

در X11، برنامه hintهای استاندارد Desktop/Below/Sticky را اعمال می‌کند. در
در سشن‌های Wayland، نسخهٔ AppImage به‌صورت خودکار از XWayland استفاده می‌کند
تا رفتار Desktop Widget و قرارگیری پنجره تا حد ممکن مشابه X11 باقی بماند.

## نصب از AppImage

فایل AppImage نسخه Linux برنامه را از صفحهٔ Releases دانلود کنید. برنامه
به‌طور پیش‌فرض از XWayland استفاده می‌کند، بنابراین روی سشن‌های Wayland نیاز به
XWayland دارید. اگر با خطای «Could not find the Qt platform plugin "xcb"» مواجه
شدید، مطمئن شوید XWayland روی سیستم نصب است (در اکثر توزیع‌ها به‌صورت پیش‌فرض
نصب است).

