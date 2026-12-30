# Thiết kế IP Watchdog Timer giao tiếp AXI4-Lite trên FPGA Arty A7-35T

- **Sinh viên thực hiện:** Trần Hữu Việt – DT070152 (Lớp DT7A)
- **Môn học:** Thực tập cơ sở 2 – Học viện Kỹ thuật Mật mã
- **Giảng viên hướng dẫn:** ThS. Nguyễn Thanh Ngọc

## Video Demo thực tế

- **Google Drive:** [Xem thư mục video demo Watchdog Timer](https://drive.google.com/drive/folders/17b4ueEm7Hc96li1K2NLPoG7Afzzyk2-P)

## Cấu trúc thư mục

- `src/`: Mã nguồn VHDL lõi Watchdog (`watchdog_core.vhd`) và giao diện Custom IP AXI4-Lite (`watchdog_ip_v1_0.vhd`, `watchdog_ip_v1_0_S00_AXI.vhd`).
- `sim/`: File Testbench mô phỏng hành vi (`tb_watchdog_core.vhd`) kiểm chứng 3 trạng thái: KICK, Ngắt (`MODE = 0`) và Reset (`MODE = 1`).
- `constraints/`: File ràng buộc gán chân trên kit Arty A7-35T (`arty_wdt.xdc`).
- `vitis/`: Mã nguồn phần mềm C (`helloworld.c`) chạy trên MicroBlaze (Vitis 2022.2).
- `Báo cáo TKHTN.docx`: Báo cáo thực hành hoàn thiện.

## Tóm tắt kết quả thực nghiệm (Arty A7-35T – 100 MHz)

- **Cấu hình:** Thời gian quá hạn `3 giây` (`LOAD = 300.000.000`), mã khóa KICK `0x5A5A5A5A`, giám sát qua UART `9600 bps, 8N1`.
- **Tài nguyên & Định thời (Vivado 2022.2):**
  - Toàn hệ thống: `1.758 LUT (8,45%)`, `1.765 FF (4,24%)`, `16 BRAM (32,0%)`.
  - Riêng lõi `watchdog_ip_0`: `155 LUT (0,75%)`, `145 FF (0,35%)`, `0 BRAM`.
  - Định thời: `WNS = 1,698 ns`, `WHS = 0,061 ns`, `Failing Endpoints = 0`.
- **3 kịch bản kiểm chứng thành công trên kit:**
  1. **Hoạt động bình thường:** Auto KICK mỗi 1 giây (`AFTER = 299.999.974`, `STAT = 0x0`), 4 đèn `LD4–LD7` nháy đều.
  2. **Giả lập treo – Chế độ Ngắt (`MODE = 0`):** Nhấn `BTN0` / gửi `'2'`, sau 3 giây kích hoạt ngắt `WdtIrqHandler`, sáng xen kẽ 2 đèn `LD4, LD6` (`0x05`) và tự khôi phục.
  3. **Giả lập treo cứng – Chế độ Reset (`MODE = 1`):** Nhấn `BTN1` / gửi `'3'`, sau 3 giây phát xung `wdt_rst_out` vào `aux_reset_in` tự động khởi động lại toàn bộ MicroBlaze.
