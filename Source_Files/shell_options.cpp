#include "cseries.h"
#include "shell_options.h"

#include <iostream>
#include <functional>
#include <sstream>

#include "FileHandler.h"
#include "Logging.h"
#include "csstrings.h"

#ifdef __WIN32__
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

static void print_usage();
static void print_version();

ShellOptions shell_options;

struct ShellOptionsOption {
	bool match(const std::string& s) {
		if (s[0] == '-') {
			if (s[1] == '-') {
				return long_name == s.substr(2);
			} else if (short_name.size()) {
				return short_name == s.substr(1);
			}
		}

		return false;
	}
	
	std::string short_name;
	std::string long_name;
	std::string help;
};

static int help_tab_stop = 33;

static std::string spaces(int num_spaces)
{
	std::string s;
	for (auto i = 0; i < num_spaces; ++i) {
		s += " ";
	}
	return s;
}

static std::ostream& operator<<(std::ostream& s, const ShellOptionsOption& o) {
	if (o.help.size())
	{
		auto num_spaces = help_tab_stop - 12 - o.long_name.size();
		
		s << "\t[";
		if (o.short_name.size())
		{
			num_spaces -= 4;
			num_spaces -= o.short_name.size();
			s << "-" << o.short_name << " | ";
		}
		
		s << "--" << o.long_name << "]" << spaces(num_spaces) << o.help << "\n";
	}

	return s;
}

struct ShellOptionsCommand : public ShellOptionsOption {
	std::function<void()> command;
};

struct ShellOptionsFlag : public ShellOptionsOption {
	bool& flag;
};

struct ShellOptionsString : public ShellOptionsOption {
	std::string& string;
};

static std::string ignore;

static const std::vector<ShellOptionsCommand> shell_options_commands {
	{"h", "help", JP_TEXT("Display this help message", "このヘルプメッセージを表示します"), print_usage},
	{"v", "version", JP_TEXT("Display the game version", "ゲームのバージョンを表示します"), print_version}
};

static const std::vector<ShellOptionsFlag> shell_options_flags {
	{"d", "debug", JP_TEXT("Allow saving of core files", "コアダンプを出力するようにします"), shell_options.debug},
	{"f", "fullscreen", JP_TEXT("Run the game fullscreen", "ゲームをフルスクリーンで起動します"), shell_options.force_fullscreen},
	{"w", "windowed", JP_TEXT("Run the game in a window", "ゲームをウィンドウモードで起動します"), shell_options.force_windowed},
	{"g", "nogl", JP_TEXT("Do not use OpenGL", "OpenGLを使用せずに起動します"), shell_options.nogl},
	{"s", "nosound", JP_TEXT("Do not access the sound card", "サウンドを無効化します"), shell_options.nosound},
	{"m", "nogamma", JP_TEXT("Disable gamma table effects (menu fades)", "ガンマエフェクトを無効化します。（メニュー画面のフェードなど）"), shell_options.nogamma},
	{"j", "nojoystick", JP_TEXT("Do not initialize joysticks", "ジョイスティックの初期化を行いません"), shell_options.nojoystick},
	{"i", "insecure_lua", "", shell_options.insecure_lua},
	{"Q", "skip-intro", JP_TEXT("Skip intro screens", "イントロスクリーンをスキップします。"), shell_options.skip_intro},
	{"e", "editor", JP_TEXT("Use editor prefs; jump directly to map", "エディタ設定を使い、マップに直接ジャンプします"), shell_options.editor},
	{"", "no-chooser", "Disable the scenario chooser", shell_options.no_chooser}
};

static const std::vector<ShellOptionsString> shell_options_strings {
	{"o", "output", JP_TEXT("With -e, output to [file] and exit on quit", "-eで[file]に出力して終了します。"), shell_options.output},
	{"l", "replay-directory", "Directory with replays to load", shell_options.replay_directory},
	{"NSDocumentRevisionsDebugMode", "", "", ignore} // annoying Xcode argument
};

std::unordered_map<int, bool> ShellOptions::parse(int argc, char** argv, bool ignore_unknown_args)
{
	shell_options.program_name = argv[0];
	--argc;
	++argv;

    std::vector<std::string> args;
    while (argc > 0)
    {
        if (strncmp(*argv, "-C", 2) == 0)
        {
            args.push_back(*argv + 2);
        }
        else
        {
            args.push_back(*argv);
        }

        --argc;
        ++argv;
    }

	std::unordered_map<int, bool> results;

    for (int i = 0; i < args.size(); i++)
    {
		const auto& arg = args[i];
		bool found = false;

		for (auto command : shell_options_commands)
		{
			if (command.match(arg))
			{
				command.command();
				exit(0);
			}
		}

		for (auto flag : shell_options_flags)
		{
			if (flag.match(arg))
			{
				found = true;
				flag.flag = true;
				break;
			}
		}

		for (auto option : shell_options_strings)
		{
			if (option.match(arg))
			{
				if (i < args.size() - 1 && args[i + 1][0] != '-')
				{
					found = true;
					results.insert({ i++ + 1, true });
                    option.string = args[i];
                }
                else
                {
					logFatal("%s requires an additional argument", arg.c_str());
                    printf(JP_TEXT("%s requires an additional argument\n", "%s は追加の引数が必要です。\n"), arg.c_str());
                    print_usage();
                    exit(1);
                }
			}
		}

		if (!found)
		{
			if (arg[0] != '-')
			{
				FileSpecifier f(arg);
				if (f.Exists())
				{
					if (f.IsDir())
					{
						shell_options.directory = arg;
					}
					else
					{
						shell_options.files.push_back(arg);
					}

					found = true;
				}
			}

			if (!found && !ignore_unknown_args)
			{
				logFatal("Unrecognized argument '%s'.", arg.c_str());
				printf(JP_TEXT("Unrecognized argument '%s'.\n", "不明な引数'%s'が入力されました。\n"), arg.c_str());
				print_usage();
				exit(1);
			}
		}

		results.insert({ i + 1, found });
	}

	return results;
}

void print_version()
{
	char app_name_version[256];
	expand_app_variables(app_name_version, "Aleph One $appLongVersion$");
	std::cout << app_name_version << std::endl;
}

void print_usage()
{
	std::ostringstream oss;

#ifdef __WIN32__
	oss << JP_TEXT("Command line switches:\n\n", "コマンドラインスイッチ：\n\n");
#else
	oss << JP_TEXT("\nUsage: ", "\n使用方法：") << shell_options.program_name << JP_TEXT(" [options] [directory] [file]\n", " [オプション] [ディレクトリ] [ファイル]\n");
#endif

	for (auto command : shell_options_commands)
	{
		oss << command;
	}

	for (auto flag : shell_options_flags)
	{
		oss << flag;
	}

	for (auto option : shell_options_strings)
	{
		oss << option;
	}

	oss << "\tdirectory" << spaces(help_tab_stop - strlen("directory") - 8)
		<< JP_TEXT("Directory containing scenario data files\n", "データが含まれているディレクトリ\n")
		
		<< "\tfile" << spaces(help_tab_stop - strlen("file") - 8)
		<< JP_TEXT("Saved game to load or film to play\n", "保存されたゲームやフィルムの再生\n")
		<< "\n"
		<< JP_TEXT("You can also use the ALEPHONE_DATA environment variable to specify\n", "この他にも、環境変数「ALEPHONE_DATA」の値を変更することで、\n")
		<< JP_TEXT("the data directory.\n", "読み込ませたいデータディレクトリを指定することができます。\n");

#ifdef __WIN32__
	MessageBoxW(NULL, utf8_to_wide(oss.str()).c_str(), JP_TEXT(L"Usage", L"使用方法"), MB_OK | MB_ICONINFORMATION);
#else
	std::cout << oss.str();
#endif
}
