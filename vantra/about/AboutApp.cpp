/*
 * Copyright 2026 Vantra Project. All rights reserved.
 * Distributed under the terms of the MIT license.
 */

#include <Application.h>
#include <Window.h>
#include <View.h>
#include <StringView.h>
#include <Bitmap.h>
#include <TranslationUtils.h>
#include <OS.h>
#include <Path.h>
#include <FindDirectory.h>
#include <Font.h>
#include <stdio.h>

class AboutView : public BView {
public:
	AboutView(BRect frame)
		: BView(frame, "AboutView", B_FOLLOW_ALL, B_WILL_DRAW),
		  fBannerBitmap(NULL)
	{
		// Try loading logo.png from standard directory or relative path if possible
		// E.g., /boot/system/non-packaged/data/vantra/brand/logo.png or similar
		// BTranslationUtils::GetBitmap("image/png", "logo.png")
		fBannerBitmap = BTranslationUtils::GetBitmap(B_TRANSLATOR_BITMAP, "/boot/system/non-packaged/data/vantra/brand/logo.png");
		if (fBannerBitmap == NULL) {
			fBannerBitmap = BTranslationUtils::GetBitmap("/boot/home/config/non-packaged/data/vantra/brand/logo.png");
		}
	}

	virtual ~AboutView()
	{
		delete fBannerBitmap;
	}

	virtual void Draw(BRect updateRect)
	{
		// Platinum background #EEEEEE
		SetHighColor(238, 238, 238);
		FillRect(Bounds());

		// 1. Banner at top: 0 to 90px height
		BRect bannerRect(0, 0, Bounds().Width(), 90);
		SetHighColor(10, 20, 40); // Dark blue / black background
		FillRect(bannerRect);

		// Draw logo on banner if available, otherwise draw colored brand bars
		if (fBannerBitmap != NULL) {
			BRrect src(fBannerBitmap->Bounds());
			BRect dst(15, 10, 75, 80);
			DrawBitmap(fBannerBitmap, src, dst);
		} else {
			// Draw simple multi-colored Vantra brand bars as fallback
			float x = 15;
			float w = 8;
			float colors[6][3] = {
				{119, 188, 31},  // Green
				{246, 208, 0},   // Yellow
				{243, 131, 27},  // Orange
				{225, 50, 34},   // Red
				{140, 45, 140},  // Purple
				{30, 136, 199}   // Blue
			};
			for (int i = 0; i < 6; i++) {
				SetHighColor(colors[i][0], colors[i][1], colors[i][2]);
				FillRect(BRect(x + i * 9, 15, x + i * 9 + 7, 75));
			}
		}

		// Banner title "Vantra"
		SetHighColor(255, 255, 255);
		BFont font;
		GetFont(&font);
		font.SetSize(32);
		font.SetFace(B_BOLD_FACE);
		SetFont(&font);
		DrawString("Vantra", BPoint(110, 58));

		// Reset font for text
		font.SetSize(12);
		font.SetFace(B_REGULAR_FACE);
		SetFont(&font);

		// 2. Version and attribution strings
		SetHighColor(0, 0, 0);
		DrawString("Vantra 0.1", BPoint(120, 120));
		
		// Attribution (MIT)
		SetHighColor(60, 60, 60);
		DrawString("Based on Haiku (MIT).", BPoint(120, 140));

		// 3. Memory stats via system_info()
		system_info info;
		if (get_system_info(&info) == B_OK) {
			char buf[256];
			
			// Built-in Memory (physical memory in MB or GB)
			double physMB = (double)info.max_pages * B_PAGE_SIZE / (1024.0 * 1024.0);
			snprintf(buf, sizeof(buf), "Built-in Memory:        %.0f MB", physMB);
			DrawString(buf, BPoint(40, 185));

			// Virtual Memory: Off
			DrawString("Virtual Memory:         Off", BPoint(40, 205));

			// Largest Unused Block (approximate or 0 if no exact chunk info)
			DrawString("Largest Unused Block:   0 MB", BPoint(40, 225));
		} else {
			DrawString("Built-in Memory:        Unknown", BPoint(40, 185));
			DrawString("Virtual Memory:         Off", BPoint(40, 205));
			DrawString("Largest Unused Block:   0 MB", BPoint(40, 225));
		}

		// 4. Copyright bottom string
		SetHighColor(80, 80, 80);
		font.SetSize(11);
		SetFont(&font);
		DrawString("© Vantra Project — копирайт уточняется", BPoint(40, 320));

		// Separator line above copyright
		SetHighColor(180, 180, 180);
		StrokeLine(BPoint(30, 295), BPoint(Bounds().Width() - 30, 295));
	}

private:
	BBitmap* fBannerBitmap;
};

class AboutWindow : public BWindow {
public:
	AboutWindow()
		: BWindow(BRect(120, 120, 120 + 480, 120 + 360), "About Vantra",
			B_TITLED_WINDOW, B_NOT_RESIZABLE | B_NOT_ZOOMABLE)
	{
		AboutView* view = new AboutView(Bounds());
		AddChild(view);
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
