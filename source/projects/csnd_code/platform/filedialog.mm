// SPDX-License-Identifier: MIT
/* filedialog.mm -- see filedialog.h. Manual reference counting (no ARC). */

#include "platform/filedialog.h"

#import <AppKit/AppKit.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>

static std::string url_path(NSURL *url) {
	if (!url || ![url isFileURL])
		return "";
	const char *p = [[url path] fileSystemRepresentation];
	return p ? p : "";
}

std::string csc::save_dialog(const std::string &default_name) {
	std::string out;
	@autoreleasepool {
		NSSavePanel *panel = [NSSavePanel savePanel];
		/* UTType is macOS 11+; the minimum is 12. The default name's extension picks the type. */
		NSMutableArray<UTType *> *types = [NSMutableArray array];
		for (NSString *ext in @[ @"csd", @"orc", @"sco", @"udo", @"inc" ])
			if (UTType *t = [UTType typeWithFilenameExtension:ext])
				[types addObject:t];
		[panel setAllowedContentTypes:types];
		NSString *name = [NSString stringWithUTF8String:default_name.c_str()];
		if (name)
			[panel setNameFieldStringValue:name];
		if ([panel runModal] == NSModalResponseOK)
			out = url_path([panel URL]);
	}
	return out;
}

std::string csc::open_dialog() {
	std::string out;
	@autoreleasepool {
		NSOpenPanel *panel = [NSOpenPanel openPanel];
		[panel setCanChooseFiles:YES];
		[panel setCanChooseDirectories:NO];
		[panel setAllowsMultipleSelection:NO];
		if ([panel runModal] == NSModalResponseOK)
			out = url_path([[panel URLs] firstObject]);
	}
	return out;
}
