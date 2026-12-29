# ShotNote

[English](README.md) | **Tiếng Việt**

Ứng dụng chụp màn hình và chú thích cho Windows, macOS và Linux, viết bằng C++17 và Qt 6 Widgets.

![Ảnh chụp với mũi tên, khoanh tròn, ghi chú, đánh số, đánh dấu và vùng làm mờ](docs/images/editor.png)

![Kéo để chọn vùng cần chụp, kèm kích thước và thanh công cụ chú thích](docs/images/select-area.png)

- **Windows 10:** đã dựng và kiểm tra.
- **Linux, X11:** đã dựng và kiểm tra trên Ubuntu 24.04 (GNOME, NVIDIA, hai màn hình).
- **Linux, Wayland:** cửa sổ mở được trong phiên GNOME thử nghiệm; chưa kiểm tra chụp màn hình.
- **macOS:** đã có mã nhưng chưa dựng thử.

Trên Linux, `scripts/app.sh package` hiện chưa kèm plugin Wayland của Qt, nên chỉ dùng bản đó trên X11.
Bản AppImage đã kèm plugin này.

## Sử dụng

| Việc cần làm | Cách làm |
| --- | --- |
| Chụp một vùng | `PrintScreen` hoặc `Ctrl+PrintScreen` (Windows, ở mọi nơi), `⌘⇧2` (macOS, ở mọi nơi), `Ctrl+N` |
| Chụp màn hình có con trỏ | `Ctrl+Shift+N`, `Ctrl+Shift+PrintScreen` (Windows, ở mọi nơi) hoặc `⌘⇧1` (macOS, ở mọi nơi) |
| Cài đặt phím tắt và ngôn ngữ | `Ctrl+,` |
| Hoàn tác / Làm lại | `Ctrl+Z` / `Ctrl+Y` hoặc `Ctrl+Shift+Z` |
| Lưu / Sao chép / Dán ảnh | `Ctrl+S` / `Ctrl+C` / `Ctrl+V` |
| Kết thúc ghi chú | `Ctrl+Enter`, `Esc`, hoặc bấm ra ngoài |
| Thu phóng | `Ctrl` + lăn chuột, `Ctrl+0` (kích thước thật), `Ctrl+9` (vừa cửa sổ) |

**Chụp một vùng:** quét khung xong, vùng chọn nằm nguyên trên màn hình, kèm một thanh công cụ nhỏ bên cạnh.

| Việc cần làm | Cách làm |
| --- | --- |
| Đổi khung | Kéo các điểm tròn để đổi kích thước; kéo bên trong bằng công cụ Chọn (`V`) để dời khung |
| Quét lại | Kéo bên ngoài khung, khi chưa vẽ gì |
| Vẽ | Chọn công cụ; các phím công cụ bên dưới cũng dùng được |
| Đổi độ dày, cỡ chữ | Lăn chuột hoặc sửa ở ô số |
| Sao chép và đóng | Nút **Sao chép**, `Enter` hoặc `Ctrl+C` |
| Lưu ra file và đóng | `Ctrl+S` |
| Làm tiếp trong cửa sổ ứng dụng | `Ctrl+O`; hình đã vẽ vẫn sửa được |
| Đóng, không sao chép | `Esc` |

**Chụp cả màn hình** bằng phím tắt: ảnh được sao chép ngay, bấm `Ctrl+V` để dán vào chương trình bất kỳ. Một ảnh nhỏ
hiện ở góc dưới bên phải trong 6 giây, hoặc lâu hơn nếu bạn để chuột trên ảnh, và không chiếm con trỏ gõ phím. Bấm vào để
mở ảnh trong ứng dụng. Nếu ảnh nhỏ đã biến mất, mở ứng dụng rồi bấm `Ctrl+V`. Khi chụp từ chính cửa sổ ứng dụng, ảnh mở
luôn trong đó và cũng được sao chép.

Trên Linux dùng Wayland, ảnh cả màn hình mở thẳng trong ứng dụng và không tự sao chép, vì Wayland không cho chương trình
chạy ngầm đặt vị trí cửa sổ hay dùng bộ nhớ tạm.

Phím công cụ: `V` chọn, `A` mũi tên, `L` đường thẳng, `R` chữ nhật, `E` khoanh tròn, `P` bút,
`H` đánh dấu, `T` ghi chú, `N` đánh số, `M` làm mờ, `C` chọn và cắt. Giữ `Shift` khi vẽ để có hình tròn,
hình vuông hoặc góc 45°.

Để cắt ảnh, bấm `C` rồi kéo để chọn vùng cần giữ. Kéo các điểm nắm để đổi kích thước, kéo bên trong để dời vùng, rồi
bấm `Enter`, bấm đúp vào vùng hoặc dùng nút **Cắt ảnh**. `Esc` để bỏ vùng chọn. Khi chưa cắt, lưu và sao chép vẫn lấy
toàn bộ ảnh.

Muốn làm lại từ đầu, dùng Sửa > Khôi phục ảnh gốc. Lệnh này bỏ mọi chú thích và phần đã cắt trong một bước, và
`Ctrl+Z` đưa chúng trở lại.

Kéo tay nắm chấm nhỏ ở đầu thanh công cụ để chuyển thanh sang cạnh khác của cửa sổ hoặc để nổi riêng. Xem > Đặt lại
thanh công cụ đưa tất cả về chỗ ban đầu, kể cả thanh đang bị ẩn. Vị trí không được lưu lại khi thoát hẳn ứng dụng.

Khi đóng cửa sổ, ứng dụng hỏi có lưu ảnh chưa lưu không, rồi tiếp tục chạy ngầm để nhận phím tắt. Ứng dụng
không có biểu tượng ở khay hệ thống: mở lại ứng dụng để hiện cửa sổ. Muốn tắt hẳn, dùng Tệp > Thoát (`Ctrl+Q`)
hoặc chạy `shotnote --quit`.

### Phím tắt và ngôn ngữ

Tệp > Cài đặt (`Ctrl+,`) đổi ngôn ngữ ngay, không cần khởi động lại. Trên Windows còn đổi được các phím tắt dùng ở mọi
nơi: bấm vào ô rồi nhấn phím mới, hoặc xóa trống ô để tắt phím đó. Chữ cái, chữ số và các phím tương tự cần đi kèm `Ctrl`,
`Alt` hoặc phím Windows. Phím mà chương trình khác đang giữ sẽ bị từ chối. **Phím mặc định** đưa về các phím ở bảng trên.

### Khởi động cùng máy tính

Bật **Khởi động cùng máy tính** trong menu Tệp (mặc định tắt). Sau khi đăng
nhập, ứng dụng chạy ngầm (`shotnote --tray`). Không cần quyền quản trị; thiết lập chỉ áp dụng cho
tài khoản hiện tại và cho đúng bản đang mở: nếu chuyển thư mục ứng dụng, hãy bật lại. Trước khi xóa ứng dụng,
hãy tắt mục này.

| Hệ | Nơi lưu |
| --- | --- |
| Windows | `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`, giá trị `shotnote` |
| macOS | `~/Library/LaunchAgents/io.github.tadangky.shotnote.plist` |
| Linux | `~/.config/autostart/shotnote.desktop` |

### Phím Print Screen trên Windows

Mục này áp dụng khi `PrintScreen` là một trong các phím tắt trong Cài đặt. Phím chỉ hoạt động khi ứng dụng đang chạy (kể cả khi chạy ngầm). Vùng chọn hiện ra ngay, không
theo thời gian hẹn giờ; nếu ảnh cũ có chú thích chưa lưu, ứng dụng hỏi khi bạn mở ảnh mới. Trong lúc ứng dụng
chạy, `PrintScreen` không còn chép màn hình vào bộ nhớ tạm như mặc định của Windows; `Alt+PrintScreen` không
đổi. Nếu bấm phím mà Windows mở công cụ cắt ảnh của nó, tắt tùy chọn dùng phím Print Screen cho công cụ đó trong Cài đặt > Trợ năng >
Bàn phím (Windows 10: Cài đặt > Dễ truy cập > Bàn phím), rồi khởi động lại ứng dụng.

### Phím tắt toàn hệ thống trên macOS

Trên macOS, Tệp > Cài đặt (`⌘,`) đổi được các phím tắt dùng ở mọi nơi: bấm vào ô rồi bấm tổ hợp phím mới. Chữ, số
và các phím tương tự cần thêm `⌘`, `⌥` hoặc `⌃`. Tránh `⌘⇧3` đến `⌘⇧6` vì công cụ chụp màn hình của macOS giữ các
phím này. Trên macOS, các phím `Ctrl` trong README được thay bằng `⌘`.

### Phím tắt toàn hệ thống trên Linux

Ứng dụng tự đăng ký phím tắt trên Windows và macOS. Trên Linux, gán phím (ví dụ `Print` trên Linux) trong cài đặt
của hệ điều hành cho lệnh `shotnote --region` hoặc `shotnote --screen`. Nếu ứng dụng đang chạy, lệnh được chuyển
tới bản đang chạy.

Trên Linux dùng GNOME (mặc định của Ubuntu), có sẵn script gán phím `Print Screen` để chọn vùng. Chạy bằng tài
khoản thường, không dùng `sudo`:

```sh
scripts/app.sh shortcut on    # Print Screen chọn vùng bằng ShotNote
scripts/app.sh shortcut off   # trả phím lại cho công cụ chụp của GNOME
```

Phím mở bản trong `build`, nên hãy chạy lại `shortcut on` sau khi chuyển thư mục mã nguồn, và chạy `shortcut off`
trước khi xóa thư mục. `Shift+PrintScreen` và `Alt+PrintScreen` vẫn giữ chức năng của GNOME.

## Dựng

Cần Qt 6.5 trở lên (Widgets, Network, Linguist Tools; Linux thêm DBus) và CMake 3.21 trở lên.

```sh
git clone https://github.com/tadangky/ShotNote.git
cd ShotNote
```

| Việc cần làm | Windows | Linux, macOS |
| --- | --- | --- |
| Tải Qt và công cụ dựng, chỉ một lần | `scripts\app.cmd setup` | `scripts/app.sh setup` |
| Dựng | `scripts\app.cmd build` | `scripts/app.sh build` |
| Chạy (tự dựng nếu chưa có) | `scripts\app.cmd run` | `scripts/app.sh run` |
| Chạy và chụp vùng ngay | `scripts\app.cmd run --region` | `scripts/app.sh run --region` |
| Chạy test | `scripts\app.cmd test` | `scripts/app.sh test` |
| Đóng gói vào `dist` (macOS: `dist/ShotNote-<phiên bản>`) | `scripts\app.cmd package` | `scripts/app.sh package` |
| Tạo bộ cài trong `dist` | `scripts\app.cmd installer` | |
| Tạo AppImage trong `dist` | | `scripts/app.sh appimage` (Linux) |
| Xóa `build` và `dist` | `scripts\app.cmd clean` | `scripts/app.sh clean` |

`run` không dựng lại khi đã có bản dựng; sau khi sửa mã, chạy `build` trước. `build`, `test` và
`package` tự đóng ứng dụng đang chạy từ `build` (bằng `shotnote --quit`). Nếu còn ảnh chưa lưu, ứng dụng sẽ hỏi
trước; script không buộc đóng khi chưa hỏi bạn. Dựng xong, mở lại bằng `run`.

Mỗi lúc chỉ có một bản ứng dụng chạy. Nếu bản đã cài hoặc AppImage đang chạy, `run` dừng lại và cho biết bản đó nằm ở
đâu. Thoát bản đó bằng `run --quit`, rồi chạy lại `run`.

Trên Windows, `scripts\app.cmd installer` cần [Inno Setup 6](https://jrsoftware.org/isdl.php) và tạo
`dist\ShotNote-Setup-<phiên bản>.exe`. Phiên bản lấy từ `project()` trong `CMakeLists.txt`, nên hãy tăng ở đó trước
khi phát hành.

- Cài cho tài khoản hiện tại, không cần quyền quản trị, vào `%LocalAppData%\Programs\ShotNote`. Chạy bộ cài mới
  hơn sẽ nâng cấp bản đã cài.
- Khi cài và gỡ, bộ cài yêu cầu ứng dụng đang chạy tự thoát trước để không mất ảnh chưa lưu.
- Khi gỡ, mục "Khởi động cùng máy tính" của bản đã cài cũng được xóa.
- Bộ cài chưa được ký số nên Windows SmartScreen có thể cảnh báo nhà phát hành không xác định.
- Không đổi `AppId` trong `installer/shotnote.iss`: Windows dùng nó để nhận ra bản đã cài.

Script tự tìm bản Qt mới nhất trong `C:\Qt` hoặc `~/Qt` (macOS tìm thêm Homebrew, Linux tìm thêm Qt của hệ
thống). Đặt `QT_DIR` để chọn bản khác, `BUILD_TYPE=Debug` để dựng bản gỡ lỗi. Bộ Qt MSVC cần chạy từ
Developer PowerShell. Sau khi đổi `QT_DIR` hoặc `WITH_PORTAL`, chạy `clean` rồi dựng lại.

### Cài Qt và công cụ dựng

`build` không tự tải gì. Trên máy chưa có Qt, chạy `setup` một lần. Lệnh này dùng
[aqtinstall](https://github.com/miurahr/aqtinstall) để tải các gói Qt chính thức, không cần tài khoản Qt, và bỏ qua
những gì đã có.

| Hệ | `setup` làm gì |
| --- | --- |
| Windows | Tải Qt, MinGW, CMake và Ninja vào `C:\Qt`. Không cần quyền quản trị hay Python. |
| Linux (x86_64) | Tải Qt vào `~/Qt`. Nếu thiếu gói hệ thống, lệnh liệt kê trước để bạn cài bằng `sudo apt`. |
| macOS | Chạy `brew install qt cmake ninja`. Chưa kiểm tra. |

- Đặt `QT_ROOT` để dùng thư mục khác `C:\Qt` hoặc `~/Qt`. Khi đó cũng phải đặt nó cho các lệnh khác.
- `setup` cài Qt 6.10.3, vì aqtinstall 3.3.0 không cài được Qt 6.11 trở lên trên Windows. Số phiên bản nằm ở đầu
  `scripts/app.ps1` và `scripts/app.sh`; hãy giữ hai file giống nhau.
- Cũng có thể dùng Qt Online Installer. Trên Windows, chọn bộ MinGW 64-bit, và MinGW, CMake, Ninja trong mục Tools.
- Bản phân phối Linux có Qt 6.5 trở lên có thể dùng gói của hệ thống. Trên Debian/Ubuntu là `build-essential cmake
  ninja-build qt6-base-dev qt6-tools-dev qt6-tools-dev-tools qt6-l10n-tools libgl1-mesa-dev`. Ubuntu 24.04 chỉ có
  Qt 6.4, quá cũ, nên hãy dùng `setup`.

### Linux AppImage

`scripts/app.sh appimage` tạo `dist/ShotNote-<phiên bản>-x86_64.AppImage`, một file khoảng 33 MB đã kèm Qt. Người
dùng chỉ cần cấp quyền chạy:

```sh
chmod +x ShotNote-1.0.1-x86_64.AppImage
./ShotNote-1.0.1-x86_64.AppImage
```

- Lệnh tải [linuxdeploy](https://github.com/linuxdeploy/linuxdeploy), plugin Qt của nó và AppImage runtime vào
  `build/appimage`, với phiên bản cố định và có kiểm tra SHA-256. Cần có `curl`.
- File chạy được trên máy có glibc bằng hoặc mới hơn máy đã tạo ra nó. Tạo trên Ubuntu 24.04 thì cần glibc 2.38 trở
  lên. Muốn hỗ trợ hệ cũ hơn, hãy tạo trên hệ cũ nhất cần hỗ trợ.
- Nếu máy không có FUSE, chạy kèm `--appimage-extract-and-run`.
- Đặt file ở một chỗ cố định, ví dụ `~/Applications`, trước khi bật "Khởi động cùng máy tính" hoặc gán phím tắt.
- `scripts/app.sh shortcut` chỉ dành cho bản trong `build`. Với AppImage, gán phím Print Screen trong cài đặt hệ
  thống cho lệnh `<đường dẫn>/ShotNote-1.0.1-x86_64.AppImage --region`.
- Nếu lệnh thất bại, xem log đầy đủ trong `build/appimage/log.txt`.

### Kiểm thử và bản dịch

CTest chạy không cần màn hình. Để thử chụp màn hình thật, chạy `test_shotnote capturesRealScreen`
trên máy có desktop. Đặt `SHOT_DIR=<thư mục>` khi chạy test để lưu ảnh giao diện sáng, tối và hẹp.

Sau khi đổi chuỗi hiển thị: `cmake --build build --target update_translations`, rồi dịch trong
`translations/shotnote_vi.ts`.

## Kiến trúc

| Thư mục trong `src` | Nội dung |
| --- | --- |
| `capture` | Chụp màn hình, chọn vùng kèm thanh công cụ, ảnh nhỏ ở góc |
| `editor` | Ảnh, chú thích và vùng vẽ |
| `ui` | Màu, kích thước và biểu tượng dùng chung |
| `app` | Cửa sổ chính, cài đặt, phím tắt, ngôn ngữ, khởi động cùng máy |

`capture` và `app` dùng `editor` và `ui`; chỉ `app` dùng `capture`. Khi include, ghi cả thư mục, ví dụ
`#include "editor/canvas.h"`.

- `Document`: ảnh gốc, danh sách chú thích và lịch sử `QUndoStack`. Ảnh gốc không bao giờ bị sửa; mỗi bước
  hoàn tác lưu trạng thái trước và sau. Tọa độ là điểm ảnh của ảnh gốc.
- `Canvas`: hiển thị và biến thao tác chuột, phím thành các bước hoàn tác được.
- `Theme`: giao diện phẳng, sáng và tối, trên Windows và Linux. Đổi màu trong `ui/theme.cpp`, không đặt màu ở từng widget.
- `ScreenCapturer`: `QScreen::grabWindow` trên Windows, macOS và X11; `PortalCapture` (xdg-desktop-portal)
  trên Wayland. Bật bằng `WITH_PORTAL`, mặc định chỉ bật trên Linux.
- `inputmethod`: bản Qt chính thức, và cả AppImage, có plugin cho IBus nhưng không có cho Fcitx. Khi `QT_IM_MODULE`
  yêu cầu Fcitx, ứng dụng thử plugin đó trước rồi nối tới Fcitx 5 qua phần hỗ trợ IBus của nó. Cần Fcitx 5 và Qt 6.7
  trở lên. Khi khởi động cùng máy, ứng dụng chờ Fcitx tối đa 10 giây. Nếu chỉ gõ được chữ không dấu, hãy mở Fcitx
  trước, rồi thoát hẳn ShotNote và mở lại.
- `RegionSelector`: một lớp phủ trên mỗi màn hình. Một vùng chọn không trải qua hai màn hình.
  Khi vẽ ngay trên đó, nó dùng chung `Document` và `Canvas` với cửa sổ chính; `RegionBar` là thanh công cụ bên cạnh.
- "Làm mờ" lấy trung bình từng khối nên ảnh xuất ra không còn điểm ảnh gốc, nhưng chữ lớn vẫn có thể đoán
  được. Với mật khẩu hoặc dữ liệu nhạy cảm, hãy cắt bỏ vùng đó.

macOS cần quyền Ghi màn hình (Screen Recording) cho ứng dụng. Tệp > Cài đặt cho biết quyền đã được cho phép chưa và
mở đúng trang trong Cài đặt hệ thống; bật xong thì khởi động lại ứng dụng.

## Giấy phép

Mã nguồn dùng [giấy phép MIT](LICENSE). Bản đóng gói có kèm các thư viện Qt, vốn có giấy phép riêng (LGPLv3
với các module dùng ở đây).
