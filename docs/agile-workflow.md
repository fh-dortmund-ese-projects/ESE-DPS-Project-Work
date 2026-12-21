# Agile development workflow

Use GitHub Issues as the backlog and pull requests as the unit of review. Work in
small increments that can be built, tested, and reviewed independently.

## 1. Capture and refine work

- Create a **User story** issue for a feature or a **Bug report** for incorrect
  behavior.
- A story should explain who benefits, the intended outcome, and testable
  acceptance criteria. Split work that cannot be completed and reviewed as one
  small change.
- Before starting, make sure the issue is understood, its acceptance criteria
  are testable, and its dependencies are clear.
- Keep ideas that are not ready for implementation in the backlog. Do not start
  app features until there is an agreed story.

## 2. Plan an iteration

When creating a GitHub Project board, use these suggested statuses:

1. **Backlog** - proposed work, not yet refined.
2. **Ready** - understood and eligible to be picked up.
3. **In progress** - actively being implemented.
4. **In review** - a pull request is open.
5. **Done** - merged and its acceptance criteria are met.

At iteration planning, select a small set of Ready issues and assign owners.
During the iteration, update the issue or board when work is blocked or changes
status. At the end, review completed work against its acceptance criteria and
note improvements for the next iteration.

## 3. Implement and review

- Create a branch from `main`, using `feature/<issue-number>-<short-name>` for
  stories and `fix/<issue-number>-<short-name>` for bugs.
- Keep commits focused; use prefixes such as `feat:`, `fix:`, `test:`, and
  `docs:` to describe their intent.
- Open a pull request against `main` and link the issue (for example,
  `Closes #123`).
- Explain the change and how it was verified. Keep the pull request scoped to
  its issue and respond to review feedback before merging.
- Merge only after review and successful CI. Close the issue when the change is
  merged and its acceptance criteria are met.

## 4. Build and test

The Maven CI workflow runs on pushes to `main` and pull requests targeting
`main`. It uses Java 17 to compile the project and run tests:

```shell
mvn --batch-mode --no-transfer-progress test
```

Run the same command locally before opening a pull request. Protect the `main`
branch in GitHub repository settings by requiring pull requests, review, and the
Maven CI check; these protections cannot be configured by a workflow file.
