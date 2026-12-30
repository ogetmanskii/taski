#include <catch2/catch_test_macros.hpp>

#include <stdexcept>

#include "processes/ProcessDescriptor.hpp"
#include "processes/ProcessFilter.hpp"

using namespace devkit;
using devkit::Processes::ProcessDescriptor;
using devkit::Processes::ProcessFilter;

namespace {

ProcessDescriptor PgDescriptor(std::wstring args = L"-D data", std::wstring cwd = L"C:/pg/data") {
  return ProcessDescriptor(L"C:\\Programs\\pgsql\\bin\\postgres.exe", args, cwd);
}

}  // namespace

TEST_CASE("ProcessFilter executable pattern matches file name only", "[unit][filter]") {
  ProcessFilter filter;
  filter.WithExecutablePattern("postgres.exe");
  ProcessDescriptor descriptor = PgDescriptor();
  REQUIRE(filter.Matches(descriptor));

  ProcessFilter other;
  other.WithExecutablePattern("pg_ctl.exe");
  ProcessDescriptor d2 = PgDescriptor();
  REQUIRE_FALSE(other.Matches(d2));
}

TEST_CASE("ProcessFilter executable pattern is case-insensitive", "[unit][filter]") {
  ProcessFilter filter;
  filter.WithExecutablePattern("POSTGRES.EXE");
  ProcessDescriptor descriptor = PgDescriptor();
  REQUIRE(filter.Matches(descriptor));
}

TEST_CASE("ProcessFilter executable pattern with slash matches full path", "[unit][filter]") {
  ProcessFilter slashFilter;
  slashFilter.WithExecutablePattern("C:/Programs/pgsql/bin/postgres.exe");
  ProcessDescriptor full = PgDescriptor();
  REQUIRE(slashFilter.Matches(full));

  ProcessFilter globFilter;
  globFilter.WithExecutablePattern("*/bin/postgres.exe");
  ProcessDescriptor glob = PgDescriptor();
  REQUIRE(globFilter.Matches(glob));

  ProcessFilter wrongPath;
  wrongPath.WithExecutablePattern("C:/other/postgres.exe");
  ProcessDescriptor wrong = PgDescriptor();
  REQUIRE_FALSE(wrongPath.Matches(wrong));
}

TEST_CASE("ProcessFilter args pattern", "[unit][filter]") {
  ProcessFilter filter;
  filter.WithCommandLineArgsPattern("*-D data*");
  ProcessDescriptor match = PgDescriptor(L"bin\\postgres -D data -p 5432");
  REQUIRE(filter.Matches(match));

  ProcessDescriptor noMatch = PgDescriptor(L"bin\\postgres -p 5432");
  REQUIRE_FALSE(filter.Matches(noMatch));
}

TEST_CASE("ProcessFilter work-dir pattern normalizes and makes absolute", "[unit][filter]") {
  ProcessFilter filter;
  filter.WithWorkingDirectoryPattern("C:\\pg\\data\\");
  ProcessDescriptor match = PgDescriptor(L"any", L"C:/pg/data");
  REQUIRE(filter.Matches(match));

  ProcessDescriptor noMatch = PgDescriptor(L"any", L"D:/elsewhere");
  REQUIRE_FALSE(filter.Matches(noMatch));
}

TEST_CASE("ProcessFilter combined patterns require all to match", "[unit][filter]") {
  ProcessFilter filter;
  filter.WithExecutablePattern("postgres.exe");
  filter.WithCommandLineArgsPattern("*-D data*");
  filter.WithWorkingDirectoryPattern("C:/pg/*");

  ProcessDescriptor all = PgDescriptor(L"-D data", L"C:/pg/data");
  REQUIRE(filter.Matches(all));

  ProcessDescriptor wrongCwd = PgDescriptor(L"-D data", L"C:/srv");
  REQUIRE_FALSE(filter.Matches(wrongCwd));

  ProcessDescriptor wrongArgs = PgDescriptor(L"--help", L"C:/pg/data");
  REQUIRE_FALSE(filter.Matches(wrongArgs));
}

TEST_CASE("ProcessFilter chained With-calls only apply the first pattern (current behavior)", "[unit][filter]") {
  // With* return a copy (*this by value), so chained calls mutate a temporary that is dropped.
  ProcessFilter filter;
  filter.WithExecutablePattern("postgres.exe").WithCommandLineArgsPattern("nonexistent-args-*");

  ProcessDescriptor onlyExeMatch = PgDescriptor(L"totally different args");
  REQUIRE(filter.Matches(onlyExeMatch));
}

TEST_CASE("Empty ProcessFilter matches everything", "[unit][filter]") {
  ProcessFilter filter;
  ProcessDescriptor descriptor = PgDescriptor();
  REQUIRE(filter.Matches(descriptor));
}

TEST_CASE("ProcessFilter Validate throws on empty filter", "[unit][filter]") {
  ProcessFilter empty;
  REQUIRE_THROWS_AS(empty.Validate(), std::runtime_error);

  ProcessFilter withExe;
  withExe.WithExecutablePattern("a.exe");
  REQUIRE_NOTHROW(withExe.Validate());
}

TEST_CASE("ProcessFilter Describe", "[unit][filter]") {
  ProcessFilter empty;
  REQUIRE(empty.Describe() == "Any process");

  ProcessFilter withExe;
  withExe.WithExecutablePattern("postgres.exe");
  REQUIRE(withExe.Describe() == "postgres.exe");

  ProcessFilter withArgs;
  withArgs.WithCommandLineArgsPattern("*-D data*");
  REQUIRE(withArgs.Describe() == "Process with args: *-D data*");

  ProcessFilter withCwd;
  withCwd.WithWorkingDirectoryPattern("C:/pg");
  REQUIRE(withCwd.Describe() == "Process with CWD: C:/pg");

  // executable pattern takes priority in Describe
  ProcessFilter combined;
  combined.WithExecutablePattern("a.exe").WithCommandLineArgsPattern("args");
  REQUIRE(combined.Describe() == "a.exe");
}
