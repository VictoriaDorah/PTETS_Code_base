# PTETS


# Run this command after cloning ! 
```
git config core.hooksPath .githooks
```

To disable ( but do not disable ! )
``` 
git config --unset core.hooksPath
```

# Instructions for commits
Assuming you already committed by accident
1. Remove exactly 1 commit softly
`git reset --soft HEAD~1`
2. Stash your changes (saves for later)
`git add .` 
then
`git stash`
3. change to a new branch
`git checkout -b BRANCH_NAME`
4. apply your stash
`git stash apply`
5. commit
`git add .`
`git commit -m'message'`
6. push
`git push`
7 on github, open a PR