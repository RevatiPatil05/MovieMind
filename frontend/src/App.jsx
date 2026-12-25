
import { useState } from 'react'
import './App.css'

function App() {
  const [userId, setUserId] = useState('')
  const [topN, setTopN] = useState(10)
  const [threads, setThreads] = useState(4)

  const [recommendations, setRecommendations] = useState([])
  const [loading, setLoading] = useState(false)
  const [error, setError] = useState('')
  const [searched, setSearched] = useState(false)

  async function handleRecommend() {
    if (!userId || Number(userId) < 1 || Number(userId) > 6040) {
      setError('Please enter a User ID between 1 and 6040.')
      return
    }

    setLoading(true)
    setError('')
    setRecommendations([])
    setSearched(false)

    try {
      const response = await fetch('http://localhost:5000/api/recommend', {
        method: 'POST',
        headers: {
          'Content-Type': 'application/json'
        },
        body: JSON.stringify({
          userId: Number(userId),
          topN,
          threads
        })
      })

      const data = await response.json()

      if (!response.ok) {
        throw new Error(data.error || 'Unable to generate recommendations.')
      }

      setRecommendations(data.recommendations)
      setSearched(true)

    } catch (err) {
      setError(err.message || 'Could not connect to the backend.')

    } finally {
      setLoading(false)
    }
  }

  return (
    <div className="app">
      <header className="navbar">
        <div className="brand">
          <span className="brand-icon">M</span>
          <span>MovieMind</span>
        </div>

        <nav>
          <a href="#home">Home</a>
          <a href="#recommend">Recommendations</a>
          <a href="#about">About</a>
        </nav>

        <div className="status">
          <span className="status-dot"></span>
          Backend connected
        </div>
      </header>

      <main id="home">
        <section className="hero">
          <div className="hero-content">
            <p className="eyebrow">OPENMP POWERED MOVIE ENGINE</p>

            <h1>
              Discover movies
              <br />
              <span>you will love.</span>
            </h1>

            <p className="hero-description">
              Explore personalized movie recommendations using
              item-based collaborative filtering and parallel
              processing with OpenMP.
            </p>

            <a href="#recommend" className="primary-button">
              Get Recommendations →
            </a>
          </div>

          <div className="hero-visual">
            <div className="movie-symbol">▶</div>
            <div className="visual-caption">
              <span>INTELLIGENT RECOMMENDATIONS</span>
              <h3>Powered by Parallel Computing</h3>
            </div>
          </div>
        </section>

        <section className="features">
          <div className="feature-card">
            <span>01</span>
            <h3>Collaborative Filtering</h3>
            <p>Find movies using similarities between items.</p>
          </div>

          <div className="feature-card">
            <span>02</span>
            <h3>OpenMP Parallelism</h3>
            <p>Use multiple CPU threads for faster processing.</p>
          </div>

          <div className="feature-card">
            <span>03</span>
            <h3>Personalized Results</h3>
            <p>Discover recommendations based on user ratings.</p>
          </div>
        </section>

        <section id="recommend" className="recommend-section">
          <div className="section-heading">
            <p className="eyebrow">YOUR MOVIE EXPERIENCE</p>
            <h2>Generate Recommendations</h2>
            <p>Configure your preferences to get started.</p>
          </div>

          <div className="recommend-panel">
            <div className="form-group">
              <label htmlFor="userId">User ID</label>
              <input
                id="userId"
                type="number"
                min="1"
                max="6040"
                placeholder="Enter your user ID"
                value={userId}
                onChange={(e) => setUserId(e.target.value)}
              />
            </div>

            <div className="form-group">
              <label htmlFor="topN">Number of recommendations</label>
              <select
                id="topN"
                value={topN}
                onChange={(e) => setTopN(Number(e.target.value))}
              >
                <option value={5}>5 Movies</option>
                <option value={10}>10 Movies</option>
              </select>
            </div>

            <div className="form-group">
              <label htmlFor="threads">OpenMP Threads</label>
              <select
                id="threads"
                value={threads}
                onChange={(e) => setThreads(Number(e.target.value))}
              >
                <option value={1}>1 Thread</option>
                <option value={2}>2 Threads</option>
                <option value={4}>4 Threads</option>
                <option value={8}>8 Threads</option>
                <option value={12}>12 Threads</option>
              </select>
            </div>

            <button
              className="generate-button"
              type="button"
              onClick={handleRecommend}
              disabled={loading}
              style={{
                cursor: loading ? 'wait' : 'pointer',
                opacity: loading ? 0.6 : 1
              }}
            >
              {loading ? 'Generating Recommendations...' : 'Generate Recommendations'}
            </button>
          </div>

          <div className="results-panel">
            {loading && (
              <>
                <div className="results-icon">⏳</div>
                <h3>Finding your movies...</h3>
                <p>
                  The OpenMP recommendation engine is processing the dataset.
                  Please wait.
                </p>
              </>
            )}

            {!loading && error && (
              <>
                <div className="results-icon">⚠️</div>
                <h3>Something went wrong</h3>
                <p>{error}</p>
              </>
            )}

            {!loading && searched && recommendations.length > 0 && (
              <>
                <div className="results-icon">🎬</div>
                <h3>Recommendations for User {userId}</h3>
                <p>
                  Here are your personalized movie recommendations.
                </p>

                <div className="movie-results">
                  {recommendations.map((movie, index) => (
                    <div className="movie-result" key={movie.id}>
                      <div className="movie-number">
                        {String(index + 1).padStart(2, '0')}
                      </div>

                      {movie.posterUrl ? (
                        <img
                          className="movie-poster"
                          src={movie.posterUrl}
                          alt={`${movie.title} poster`}
                          onError={(e) => {
                            e.currentTarget.style.display = 'none'
                          }}
                        />
                      ) : (
                        <div className="movie-poster poster-placeholder">
                          🎬
                        </div>
                      )}

                      <div className="movie-details">
                        <h4>{movie.title}</h4>
                        <p>{movie.genres}</p>
                      </div>

                      <div className="movie-score">
                        <span>Score</span>
                        <strong>{Number(movie.score).toFixed(3)}</strong>
                      </div>
                    </div>
                  ))}
                </div>
              </>
            )}

            {!loading && !error && !searched && (
              <>
                <div className="results-icon">🎬</div>
                <h3>Your recommendations will appear here</h3>
                <p>
                  Enter your User ID, choose your preferences, and generate
                  personalized movie recommendations.
                </p>
              </>
            )}
          </div>
        </section>

        <section id="about" className="about-section">
          <p className="eyebrow">ABOUT THE PROJECT</p>
          <h2>Smart Recommendations. Faster Computing.</h2>
          <p>
            This project implements item-based collaborative
            filtering using cosine similarity. It compares
            sequential and OpenMP parallel execution to study
            performance and scalability.
          </p>
        </section>
      </main>

      <footer>
        <p>MovieMind | OpenMP Movie Recommendation System</p>
        <p>Built with React and C</p>
      </footer>
    </div>
  )
}

export default App
