#include "cseries.h"
#include "shell_options.h"
#include "shell.h"
#include "csstrings.h"
#include "Logging.h"
#include "alephversion.h"
#include <SDL2/SDL_main.h>

int main(int argc, char** argv)
{
	// Print banner (don't bother if this doesn't appear when started from a GUI)
	char app_name_version[256];
	expand_app_variables(app_name_version, "Aleph One $appLongVersion$");
	printf("%s\n%s\n\n"
		"Original code by Bungie Software <http://www.bungie.com/>\n"
		"Additional work by Loren Petrich, Chris Pruett, Rhys Hill et al.\n"
		"TCP/IP networking by Woody Zenfell\n"
		"SDL port by Christian Bauer <Christian.Bauer@uni-mainz.de>\n"
#if defined(__MACH__) && defined(__APPLE__)
		JP_TEXT("Mac OS X/SDL version by Chris Lovell, Alexander Strange, and Woody Zenfell\n", "Mac OS X/SDLバージョンは、Chris Lovell, Alexander Strange, and Woody Zenfell氏らによって作られました。\n")
#endif
		JP_TEXT("\nThis is free software with ABSOLUTELY NO WARRANTY.\n", "\nこのプログラムは有用であることを願って頒布されますが、*全くの無保証 *です。\n")
		JP_TEXT("You are welcome to redistribute it under certain conditions.\n", "商業可能性の保証や特定目的への適合性は、言外に示されたものも 含め、全く存在しません。\n")
		JP_TEXT("For details, see the file COPYING.\n", "詳しくはGNU 一般公衆利用許諾書をご覧ください。\n")
#if defined(__WIN32__)
		// Windows is statically linked against SDL, so we have to include this:
		JP_TEXT("\nSimple DirectMedia Layer (SDL) Library included under the terms of the\n", "\nSimple DirectMedia Layer (SDL) ライブラリは、\n")
		JP_TEXT("GNU Library General Public License.\n", "GNU 一般公衆利用許諾書によってライセンスされています。\n")
		JP_TEXT("For details, see the file COPYING.SDL.\n", "詳細については、COPYING.SDLを参考にしてください。\n")
#endif
#if !defined(DISABLE_NETWORKING)
		JP_TEXT("\nBuilt with network play enabled.\n", "\nこのビルドは、ネットワークプレイが有効です。\n")
#endif
		, app_name_version, A1_HOMEPAGE_URL
	);

	shell_options.parse(argc, argv);

	auto code = 0;
	try {
		// Initialize everything
		initialize_application();

		for (std::vector<std::string>::iterator it = shell_options.files.begin(); it != shell_options.files.end(); ++it)
		{
			if (handle_open_document(*it))
			{
				break;
			}
		}

		// Run the main loop
		main_event_loop();
	}
	catch (std::exception& e) {
		fprintf(stderr, "Unhandled exception: %s\n", e.what());
		try
		{
			logFatal(JP_TEXT("Unhandled exception: %s", "捕捉されなかった例外が発生しました：%s"), e.what());
		}
		catch (...)
		{
		}
		code = 1;
	}
	catch (...) {
		try
		{
			logFatal(JP_TEXT("Unknown exception", "例外が発生しました。"));
		}
		catch (...)
		{
		}
		code = 1;
	}

	try
	{
		shutdown_application();
	}
	catch (...)
	{

	}
	return code;
}
