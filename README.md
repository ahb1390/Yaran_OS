# 🐧 Yaran OS

**Yaran OS** یک سیستم‌عامل ۳۲ بیتی ماژولار و کاملاً تفریحی است که با زبان C و Assembly نوشته شده.  
ایدهٔ اصلی آن **سرگرمی و آموزش** توسعهٔ سیستم‌عامل‌های ساده است – درست مثل روزهای خوب گذشته!  

همه چیز در **حالت متنی** (VGA Text Mode) اجرا می‌شود: یک پوستهٔ تعاملی با امکانات واقعی، یک فایل سیستم مجازی داخل RAM، و کلی بازی کلاسیک که می‌توانید مستقیماً از خط فرمان اجرا کنید.

---

## ✨ ویژگی‌های اصلی

- **کرنل ۳۲ بیتی محافظت‌شده (Protected Mode)**
- **پوستهٔ تعاملی (Shell)** با قابلیت تاریخچه (↑/↓) و ویرایش کامل خط
- **فایل سیستم مجازی (VFS)** در حافظه  
  (`list`, `sakhtan`, `neveshtan`, `khondan`, `pakf`, `virayesh`)
- **درایورهای سخت‌افزاری پایه** : VGA، کیبورد PS/2، تایمر PIT
- **مجموعه‌ای از بازی‌های جذاب CLI** :
  - 🐍 **Snake** – مار گرسنهٔ خاطره‌انگیز
  - 🧩 **2048** – پازل اعتیادآور اعداد
  - 🧱 **Tetris** – بلوک‌های چرخان همیشگی
  - 👻 **Pac-Man** – شکار روح‌ها در هزارتو
  - 👾 **Space Invaders** – نبرد با مهاجمان فضایی
  - 💣 **Minesweeper** – مین‌روب دقیق و دوست‌داشتنی
- **معماری کاملاً ماژولار** – هر بخش (VGA, Shell, VFS, Games) در پوشهٔ جداگانه قرار دارد.
- **ساخت و اجرای بسیار آسان** – فقط با یک `make` کل پروژه ساخته و آمادهٔ تست می‌شود.

---

## ⚙️ پیش‌نیازها (Parch / Arch Linux)

```bash
sudo pacman -S base-devel nasm grub xorriso mtools qemu-desktop
```

| بسته | کاربرد |
|------|--------|
| `base-devel` | کامپایلر C، binutils و make |
| `nasm` | اسمبلر (start.asm و isr_stubs.asm) |
| `grub` | بوت‌لودر + grub-mkrescue |
| `xorriso` | ساخت ISO |
| `mtools` | ابزارهای FAT برای GRUB |
| `qemu-desktop` | شبیه‌ساز برای تست |

---

## 🚀 ساخت و اجرا

```bash
git clone https://git.nulltux.ir/ahb1390/yaran-os.git
cd yaran-os
make clean && make
make run
```

پس از چند لحظه پنجرهٔ QEMU باز می‌شود و Yaran OS با لوگوی خود بوت می‌گردد.  
در خط فرمان `YaranOS>` می‌توانید این دستورات را اجرا کنید:

| دستور | عملکرد |
|------|--------|
| `komak` | نمایش راهنمای دستورات |
| `list` | نمایش فایل‌های موجود |
| `sakhtan <name>` | ساخت یک فایل جدید |
| `neveshtan <name> <matn>` | نوشتن متن در فایل |
| `khondan <name>` | خواندن محتوای فایل |
| `pakf <name>` | حذف فایل |
| `virayesh <name>` | ویرایش فایل |
| `snake` | بازی Snake |
| `2048` | بازی 2048 |
| `tetris` | بازی Tetris |
| `pacman` | بازی Pac-Man |
| `invaders` | بازی Space Invaders |
| `minesweeper` | بازی Minesweeper |
| `pak` | پاک کردن صفحه |
| `khorooj` | خاموش کردن سیستم |
| `naskheh` | نمایش نسخه |
| `tarikh` | نمایش تاریخ (Placeholder) |

---

## 📁 ساختار پروژه

```
yaran-os/
├── boot/grub/grub.cfg          # تنظیمات GRUB
├── kernel/
│   ├── start.asm               # راه‌انداز ۳۲ بیتی و پشته
│   ├── link.ld                 # اسکریپت لینکر
│   ├── core/main.c             # تابع main()
│   ├── drivers/                # درایورهای VGA, keyboard, ...
│   ├── vfs/                    # فایل سیستم مجازی
│   └── shell/                  # پوستهٔ تعاملی
├── lib/                        # توابع کتابخانه‌ای (رشته، اعداد، ...)
├── games/                      # بازی‌ها
│   ├── snake.c
│   ├── 2048.c
│   ├── tetris.c
│   ├── pacman.c
│   ├── invaders.c
│   └── minesweeper.c
└── Makefile                    # سیستم ساخت
```

---

## 📜 مجوز

این پروژه تحت مجوز **GNU General Public License v3.0** منتشر شده است.  
متن کامل مجوز در فایل [LICENSE](LICENSE) موجود است.

---

---
## 📎 چنل بله :
### 🔗 **[https://ble.ir/yaran_os](https://ble.ir/yaran_os)**

---

## 💝 حمایت مالی

اگر از این پروژه استفاده می‌کنید و براتون مفید بوده، می‌تونید از طریق لینک زیر حمایت کنید:

### 🔗 **[https://daramet.com/yaran_os](https://daramet.com/yaran_os)**

حتی یک حمایت کوچیک، انگیزه من برای توسعه بیشتر این نوع پروژه‌ها رو چند برابر می‌کنه!
## 🙏 تقدیر و تشکر

- با تشکر nulltux.ir که سرور گیت داخلی در اختیار بنده قرار دادند 
- با تشکر از deepseek برای نوشتن game ها وREADME.md ‍
---

