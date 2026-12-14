// SPDX-License-Identifier: GPL-3.0-only
// Deploy this run's "github-pages" artifact to GitHub Pages, for site.yml and release.yml (run by actions/github-script).
// Why not actions/deploy-pages: it names every deployment by the commit (GITHUB_SHA), and Pages keeps the first
// deployment of a name. A release tagged on the commit main already published ("Publish the site" right after the
// merge) then "deployed" with success and changed nothing: v0.0.8 on f184a47 left the site on 0.0.7 (2026-12-11).
// Pages wants a commit of this repository as the name: "<sha>-<run>-<attempt>" got HTTP 500, 40 made-up hex digits
// got 404 (2026-12-11). So each deploy makes its own empty commit on top of this run's (same tree, message naming the
// run), points the branch "pages-deploy" at it (only so the commit stays; nothing builds from it, and a push made with
// the run's token starts no workflow), and deploys under that commit. If that fails, it deploys as this run's commit,
// deploy-pages' way.
module.exports = async ({ github, context, core }) => {
  const { owner, repo } = context.repo
  const attempt = process.env.GITHUB_RUN_ATTEMPT || '1'

  const { data } = await github.rest.actions.listWorkflowRunArtifacts({
    owner, repo, run_id: context.runId, name: 'github-pages', per_page: 100
  })
  const arts = data.artifacts.filter(a => !a.expired).sort((a, b) => b.id - a.id)
  if (!arts.length) throw new Error('no "github-pages" artifact in this run')
  const art = arts[0]
  core.info(`artifact ${art.id} (${art.size_in_bytes} B), commit ${context.sha}`)

  let unique = context.sha
  try {
    const head = await github.rest.git.getCommit({ owner, repo, commit_sha: context.sha })
    const made = await github.rest.git.createCommit({
      owner, repo, tree: head.data.tree.sha, parents: [context.sha],
      message: `Pages deploy: ${context.workflow} run ${context.runId}, attempt ${attempt}, of ${context.sha}`
    })
    unique = made.data.sha
    try {
      await github.rest.git.updateRef({ owner, repo, ref: 'heads/pages-deploy', sha: unique, force: true })
    } catch (e) {
      if (e.status !== 422 && e.status !== 404) throw e
      await github.rest.git.createRef({ owner, repo, ref: 'refs/heads/pages-deploy', sha: unique })
    }
    core.info(`build version ${unique} (branch pages-deploy)`)
  } catch (e) {
    core.warning(`no deploy commit (${e.status || e.message}); deploying as ${context.sha}, which Pages ignores if it ` +
      'already has a deployment of this commit')
    unique = context.sha
  }

  const create = async version => github.request('POST /repos/{owner}/{repo}/pages/deployments', {
    owner, repo, artifact_id: art.id, pages_build_version: version, oidc_token: await core.getIDToken()
  })
  let created
  try {
    created = await create(unique)
  } catch (e) {
    if (unique === context.sha) throw e
    core.warning(`Pages refused build version ${unique} (${e.status}); deploying as ${context.sha}, which Pages ` +
      'ignores if it already has a deployment of this commit')
    created = await create(context.sha)
  }
  const id = created.data.id || created.data.status_url.split('/').pop()
  core.setOutput('page_url', created.data.page_url)
  core.info(`deployment ${id}: ${created.data.page_url}`)

  const failed = ['deployment_failed', 'deployment_content_failed', 'deployment_cancelled', 'deployment_lost',
    'deployment_perms_error']
  const until = Date.now() + 10 * 60 * 1000
  while (Date.now() < until) {
    await new Promise(r => setTimeout(r, 5000))
    let status
    try {
      status = (await github.request('GET /repos/{owner}/{repo}/pages/deployments/{id}', { owner, repo, id })).data.status
    } catch (e) {
      core.warning(`status: ${e.message}`)
      continue
    }
    core.info(`status: ${status}`)
    if (status === 'succeed') {
      // The artifact has done its job: delete it now rather than let it count against the account's Actions storage
      // until it expires (the repo is private; the quota is shared with every other private repo and Packages).
      try {
        await github.rest.actions.deleteArtifact({ owner, repo, artifact_id: art.id })
        core.info(`artifact ${art.id} deleted`)
      } catch (e) {
        core.warning(`artifact ${art.id} kept (${e.status || e.message}); it expires after its retention-days`)
      }
      return
    }
    if (failed.includes(status)) throw new Error(`Pages deployment ${id}: ${status}`)
  }
  throw new Error(`Pages deployment ${id}: no final status after 10 minutes`)
}
