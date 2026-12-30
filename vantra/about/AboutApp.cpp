/*
 * Copyright 2026 Vantra Project. All rights reserved.
 * Distributed under the terms of the MIT license.
 *
 * "About Vantra" window. Layout follows the classic System 8 About dialog:
 * a photo banner with the name and a monochrome mark, then the memory
 * figures and a footer. The logo and banner are installed by about/Jamfile.
 */

#include <Application.h>
#include <Bitmap.h>
#include <Font.h>
#include <OS.h>
#include <TranslationUtils.h>
#include <View.h>
#include <Window.h>

#include <stdio.h>

static const char* kBannerPath = "/boot/system/non-packaged/data/vantra/vantra-about-banner.png";
static const char* kLogoPath = "/boot/system/non-packaged/data/vantra/vantra-logo-mono-white.png";

static const float kWidth = 480;
static const float kHeight = 340;
static const float kBannerHeight = 120;


class AboutView : public BView {
public:
	AboutView(BRect frame)
		: BView(frame, "AboutView", B_FOLLOW_ALL, B_WILL_DRAW),
		  fBanner(NULL),
		  fLogo(NULL)
	{
		fBanner = BTranslationUtils::GetBitmapFile(kBannerPath);
		fLogo = BTranslationUtils::GetBitmapFile(kLogoPath);

		system_info info;
		if (get_system_info(&info) == B_OK) {
			fMemoryMB = (double)info.max_pages * B_PAGE_SIZE / (1024.0 * 1024.0);
			fFreeMB = (double)(info.max_pages - info.used_pages) * B_PAGE_SIZE
				/ (1024.0 * 1024.0);
		}
	}

	virtual ~AboutView()
	{
		delete fBanner;
		delete fLogo;
	}

	virtual void AttachedToWindow()
	{
		SetViewColor(221, 221, 221);
	}

	virtual void Draw(BRect updateRect)
	{
		(void)updateRect;
		BRect b = Bounds();

		// Platinum body
		SetHighColor(221, 221, 221);
		FillRect(b);

		// Banner: photo from the wallpaper, or black if the file is missing.
		BRect banner(0, 0, b.Width(), kBannerHeight);
		if (fBanner != NULL) {
			DrawBitmap(fBanner, fBanner->Bounds(), banner);
		} else {
			SetHighColor(8, 12, 24);
			FillRect(banner);
		}

		// Name in the banner, in a serif face to match the classic look.
		BFont big(be_bold_font);
		big.SetSize(34);
		SetFont(&big);
		SetHighColor(255, 255, 255);
		SetLowColor(0, 0, 0);
		DrawString("Vantra", BPoint(140, 78));

		// Monochrome mark at the right end of the banner.
		if (fLogo != NULL) {
			BRect dst(b.Width() - 84, 14, b.Width() - 24, 14 + 66);
			DrawBitmap(fLogo, fLogo->Bounds(), dst);
		}

		// Version and attribution.
		BFont normal(be_plain_font);
		normal.SetSize(12);
		SetFont(&normal);
		SetHighColor(0, 0, 0);
		DrawString("Vantra 0.1", BPoint(140, 150));
		DrawString("Based on Haiku (MIT)", BPoint(140, 166));

		// Memory figures.
		char line[64];
		float y = 206;
		snprintf(line, sizeof(line), "Built-in Memory:\t%.0f MB", fMemoryMB);
		DrawString("Built-in Memory:", BPoint(40, y));
		snprintf(line, sizeof(line), "%.0f MB", fMemoryMB);
		DrawString(line, BPoint(190, y));

		y += 18;
		DrawString("Virtual Memory:", BPoint(40, y));
		DrawString("Off", BPoint(190, y));

		y += 18;
		DrawString("Free Memory:", BPoint(40, y));
		snprintf(line, sizeof(line), "%.0f MB", fFreeMB);
		DrawString(line, BPoint(190, y));

		// Divider and footer.
		SetHighColor(128, 128, 128);
		StrokeLine(BPoint(20, b.bottom - 44), BPoint(b.right - 20, b.bottom - 44));
		SetHighColor(96, 96, 96);
		DrawString("\u00a9 Vantra Project \u2014 копирайт уточняется",
			BPoint(40, b.bottom - 22));
	}

private:
	BBitmap* fBanner;
	BBitmap* fLogo;
	double fMemoryMB = 0;
	double fFreeMB = 0;
};


class AboutWindow : public BWindow {
public:
	AboutWindow()
		: BWindow(BRect(100, 100, 100 + kWidth, 100 + kHeight), "About Vantra",
			B_TITLED_WINDOW, B_NOT_RESIZABLE | B_NOT_ZOOMABLE)
	{
		AddChild(new AboutView(Bounds()));
	}

	virtual bool QuitRequested()
	{
		be_app->PostMessage(B_QUIT_REQUESTED);
		return true;
	}
};


class AboutApp : public BApplication {
public:
	AboutApp()
		: BApplication("application/x-vnd.Vantra-About")
	{
	}

	virtual void ReadyToRun()
	{
		AboutWindow* window = new AboutWindow();
		window->Show();
	}
};


int
main()
{
	AboutApp app;
	app.Run();
	return 0;
}
