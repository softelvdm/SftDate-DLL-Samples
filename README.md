# SftDate/DLL Samples

C and C++/MFC sample projects for **SftDate/DLL 2.0**, two Win32 controls, a date field with a dropdown calendar and time selection and a month calendar, for applications written in C, C++ and MFC.

![The SftDate/DLL DemoSample with date, time and range fields, a month calendar and its options](images/sftdate-dll.png)

**[Product page and free trial](https://softelvdm.com/Store/Product-Detail/Name/SftDate%20DLL%202%200?ProductId=3140)** · **[Documentation](https://softelvdm.com/Documentation/SftDate%20DLL%202%200)**

## What SftDate/DLL does

- Date fields for a date, a time, a date and time or a range of dates, in the culture's short and long formats or a custom format
- Editing one part of the value at a time with the keyboard, the mouse wheel and up/down buttons, or free-form typing parsed in the culture
- Empty fields with a placeholder text, an optional check box and a Clear button, and a dropdown with a calendar, a time list or a clock face
- A month calendar with one or more months, month, year, decade and century views, ranges of dates, week numbers, Today and Clear buttons, and special dates such as holidays
- Any culture and its calendar system, including the Japanese, Hijri, Hebrew and Persian calendars, and right-to-left layouts
- Dark mode through `SftDate_SetDarkMode` (`SFTDATE_DARKMODE_AUTO` follows the Windows light/dark setting, the default is `SFTDATE_DARKMODE_OFF`), Windows High Contrast, Per-Monitor DPI, and UI Automation for screen readers
- C and C++ with Visual Studio, with the MFC classes supplied as source code, for 64-bit, 32-bit and ARM64 applications on Windows 10 and later, and static libraries for 32-bit and 64-bit applications
- Applications you build with SftDate/DLL ship royalty-free, with only the DLL redistributed

## Samples

| Sample | C | MFC | Shows |
| --- | --- | --- | --- |
| DemoSample | [C/DemoSample](C/DemoSample) | [MFC/DemoSample](MFC/DemoSample) | Ten date fields of every kind and a month calendar, with options for the culture and calendar system, dark mode, high contrast, buttons, the dropdown, week numbers, holidays and more; the MFC version uses `CSftDate` and `CSftCalendar` through `DDX_Control` |
| EventViewer | [C/EventViewer](C/EventViewer) | [MFC/EventViewer](MFC/EventViewer) | An appointment field that refuses weekends, a due date that accepts "+n" and "-n" days and a month calendar, with every notification logged |

The documentation's [Samples](https://softelvdm.com/Documentation/SftDate%20DLL%202%200/Topic/g_samples) topic has a page for each sample.

## Building the samples

1. Install SftDate/DLL from the [product page](https://softelvdm.com/Store/Product-Detail/Name/SftDate%20DLL%202%200?ProductId=3140); the free trial works. Setup installs the product in `C:\Program Files (x86)\Softelvdm\SftDate DLL 2.0`, where the sample projects find its `Include` and `Lib` folders, and installs the DLLs in the Windows system folder, so the samples run as built.
2. Open a sample's `.sln` file in Visual Studio 2022 or later and run it. Each project builds 32-bit (Win32) and 64-bit (x64) applications.

If the product is installed in another folder, set the `SftDateDLLDir` environment variable to that folder, or change the default in `Directory.Build.props`.

## AI coding assistants

GitHub Copilot, Claude Code and other assistants that support remote MCP servers can search and read the SftDate/DLL documentation through `https://softelvdm.com/mcp` after you sign in once with a softelvdm.com account. The documentation is also published as [llms.txt](https://softelvdm.com/llms.txt).

## License

The sample code in this repository is available under the [MIT License](LICENSE), so you can copy it into your own applications. SftDate/DLL itself is commercial software, licensed under the [Softel vdm License Agreement](https://softelvdm.com/Purchase/License%20Agreement).
