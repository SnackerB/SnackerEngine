#include "Log.h"

#ifdef _WIN32
#include <Windows.h>
#else
#include <unistd.h>
#endif

namespace SnackerEngine
{
#ifdef _WIN32
	constexpr WORD LOG_COLOR_ERROR = 12;
	constexpr WORD LOG_COLOR_WARNING = 14;
	constexpr WORD LOG_COLOR_INFO = 15;
#else
	// ANSI escape codes
	constexpr const char* LOG_COLOR_ERROR = "\033[91m"; // Red
	constexpr const char* LOG_COLOR_WARNING = "\033[93m"; // Yellow
	constexpr const char* LOG_COLOR_INFO = "\033[0m"; // Default color of the terminal
#endif

	ErrorLogger errorLogger;
	WarningLogger warningLogger;
	InfoLogger infoLogger;

#ifdef _WIN32
	static void setConsoleColorInternal(WORD color)
	{
		SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
	}
#else
	static void setConsoleColorInternal(const char* color)
	{
		// Don't print the escape codes if the output is redirected, e.g. to a file
		static const bool isTerminal = isatty(STDOUT_FILENO);
		if (isTerminal) std::cout << color;
	}
#endif

	void Logger::resetConsoleColor()
	{
		setConsoleColorInternal(LOG_COLOR_INFO);
	}

	Logger& Logger::operator<<(const LOGGER& token)
	{
		switch (token)
		{
		case LOGGER::BEGIN:
		{
			startLog();
			return *this;
		}
		case LOGGER::ENDL:
		{
			*this << '\n';
			if (mode == LOG_MODE::FILE) file.flush();
			return *this;
		}
		default:
			return *this;
		}
	}

	void Logger::logToConsole()
	{
		file.close();
		mode = LOG_MODE::CONSOLE;
	}

	bool Logger::logToFile(const std::string& filename)
	{
		std::ofstream newFile(filename, std::ios::app); // Open in "append" mode
		if (!newFile) return false;
		file = std::move(newFile);
		mode = LOG_MODE::FILE;
		return true;
	}

	void ErrorLogger::startLog()
	{
		*(static_cast<Logger*>(this)) << "[ERROR]: ";
	}

	void ErrorLogger::setConsoleColor()
	{
		setConsoleColorInternal(LOG_COLOR_ERROR);
	}

	void WarningLogger::startLog()
	{
		*(static_cast<Logger*>(this)) << "[WARNING]: ";
	}

	void WarningLogger::setConsoleColor()
	{
		setConsoleColorInternal(LOG_COLOR_WARNING);
	}

	void InfoLogger::startLog()
	{
		*(static_cast<Logger*>(this)) << "[INFO]: ";
	}

	void InfoLogger::setConsoleColor()
	{
		setConsoleColorInternal(LOG_COLOR_INFO);
	}
}
