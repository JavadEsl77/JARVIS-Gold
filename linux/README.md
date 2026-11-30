# J.A.R.V.I.S Gold for Linux

نسخهٔ مستقل لینوکس با Qt 6 و QML. این پوشه به کد Win32 موجود وابسته نیست و
ساختار نسخهٔ ویندوز را تغییر نمی‌دهد.

## پیش‌نیازها

- Qt 6.5 یا جدیدتر: Quick، Quick Controls 2 و Network
- CMake 3.21 یا جدیدتر
- کامپایلر C++20
- کتابخانهٔ توسعهٔ X11 برای حالت Desktop در X11 (اختیاری)

## ساخت

```bash
cmake -S linux -B build-linux -DCMAKE_BUILD_TYPE=Release
cmake --build build-linux -j
./build-linux/jarvis-gold
```

در X11، برنامه hintهای استاندارد Desktop/Below/Sticky را اعمال می‌کند. در
Wayland، به‌دلیل محدودیت موقعیت‌دهی سراسری پنجره‌ها، برنامه به شکل پنجرهٔ
شفاف، بدون قاب و شناور اجرا می‌شود.

